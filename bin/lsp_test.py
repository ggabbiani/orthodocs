#!/usr/bin/env python3
#
# LSP end-to-end test: sends a sequence of messages to the language server
# and compares its replies with the expected ones. The source root is the one
# of 'initialize' (rootUri), unless given among the SERVER OPTIONS.
#
# This file is part of the 'OrthoDocs' (ODOX) project.
#
# Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
#
# SPDX-License-Identifier: GPL-3.0-or-later
#
# usage: lsp_test.py [--exit CODE] SERVER INPUT.json EXPECTED.json [SERVER OPTIONS...]
#
# INPUT.json    : JSON array of messages sent in sequence to the server
# EXPECTED.json : JSON array of the messages expected from the server, in the
#                 same order; the string "<any>" matches any value
#
# In both files the string "${SRC_ROOT}" is replaced with the file URI of the
# directory containing INPUT.json, "${SRC_PARENT}" with the one of its parent
# and "${SRC_PARENT_PATH}" with the path of its parent (files outside the
# source root).

import argparse
import json
import pathlib
import subprocess
import sys

ANY = "<any>"

def frame(message):
  content = json.dumps(message).encode("utf-8")
  return b"Content-Length: %d\r\n\r\n" % len(content) + content

def unframe(data):
  messages = []
  while data:
    header, sep, rest = data.partition(b"\r\n\r\n")
    if not sep:
      raise ValueError("malformed output: %r" % data[:80])
    length = None
    for line in header.split(b"\r\n"):
      name, _, value = line.partition(b":")
      if name.strip().lower() == b"content-length":
        length = int(value)
    if length is None:
      raise ValueError("missing Content-Length in %r" % header)
    messages.append(json.loads(rest[:length].decode("utf-8")))
    data = rest[length:]
  return messages

def match(expected, actual, path="$"):
  if expected == ANY:
    return []
  if isinstance(expected, dict):
    if not isinstance(actual, dict):
      return ["%s: expected an object, got %r" % (path, actual)]
    errors = []
    for key in sorted(set(expected) | set(actual)):
      if key not in actual:
        errors.append("%s.%s: missing" % (path, key))
      elif key not in expected:
        errors.append("%s.%s: unexpected %r" % (path, key, actual[key]))
      else:
        errors += match(expected[key], actual[key], "%s.%s" % (path, key))
    return errors
  if isinstance(expected, list):
    if not isinstance(actual, list) or len(expected) != len(actual):
      return ["%s: expected %r, got %r" % (path, expected, actual)]
    errors = []
    for i, (e, a) in enumerate(zip(expected, actual)):
      errors += match(e, a, "%s[%d]" % (path, i))
    return errors
  return [] if expected == actual else ["%s: expected %r, got %r" % (path, expected, actual)]

def load(path, src_root):
  text   = pathlib.Path(path).read_text(encoding="utf-8")
  parent = pathlib.Path(path).resolve().parent.parent
  # with "/" separators, as CMake passes the paths to the server (--lib-path)
  text   = text.replace("${SRC_PARENT_PATH}", json.dumps(parent.as_posix())[1:-1])
  return json.loads(text.replace("${SRC_ROOT}", src_root).replace("${SRC_PARENT}", src_root.rsplit("/", 1)[0]))

def main():
  parser = argparse.ArgumentParser()
  parser.add_argument("--exit", type=int, default=0, help="expected server exit code")
  parser.add_argument("server")
  parser.add_argument("input")
  parser.add_argument("expected")
  parser.add_argument("options", nargs=argparse.REMAINDER)
  args = parser.parse_args()

  root     = pathlib.Path(args.input).resolve().parent
  src_root = root.as_uri()
  messages = load(args.input, src_root)
  expected = load(args.expected, src_root)

  process = subprocess.run(
    [args.server] + args.options,
    input=b"".join(frame(m) for m in messages),
    capture_output=True,
    timeout=60,
  )
  sys.stderr.write(process.stderr.decode("utf-8", "replace"))
  actual = unframe(process.stdout)

  errors = []
  if process.returncode != args.exit:
    errors.append("exit code: expected %d, got %d" % (args.exit, process.returncode))
  if len(actual) != len(expected):
    errors.append("expected %d messages, got %d" % (len(expected), len(actual)))
  for i, (e, a) in enumerate(zip(expected, actual)):
    errors += match(e, a, "message[%d]" % i)

  if errors:
    print("\n".join(errors))
    print("--- actual messages:")
    print(json.dumps(actual, indent=2, ensure_ascii=False))
    return 1
  print("%d messages as expected" % len(actual))
  return 0

if __name__ == "__main__":
  sys.exit(main())
