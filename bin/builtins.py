#!/usr/bin/env python3
#
# Generates lsp/builtins/builtins.scad, the OpenSCAD built-ins known to the
# language server, from the OpenSCAD sources: one empty definition per
# built-in variable, function and module, its annotation listing the usage
# forms OpenSCAD registers with it.
#
#   builtins.py --openscad DIR [--fetch] [--out FILE] [--minimum N]
#
# DIR is an OpenSCAD source tree: only its 'src' directory is read. With
# --fetch, DIR is first created or updated as a shallow sparse clone of the
# OpenSCAD 'master' branch ('src' only).
#
# What is read from the sources:
# - functions and modules: the Builtins::init() registrations, with their
#   usage forms; a module registered with an experimental feature is marked
#   so. The parameters are the names passed to Parameters::parse() by the C++
#   function implementing the built-in (or by a function it passes its
#   arguments to): the positional ones, then the ones accepted only by name.
#   Built-ins reading their arguments by position only (i.e. 'abs') have none;
# - deprecated modules: the 'deprecations' map of the Builtins class, the one
#   OpenSCAD reads for its warnings, with their replacement; the annotation of
#   a deprecated module starts with 'Deprecated: ', the language server marks
#   it so. A deprecation of a name with no module registered is reported and
#   ignored (OpenSCAD checks only the modules);
# - variables: the assignments in the Builtins constructor, with their
#   default value, then the names set with set_variable() and the special
#   variables read as parameters (i.e. parameters["$fe"]);
# - the OpenSCAD keywords (lexer.l): a registration named after one of them
#   (i.e. 'for', 'if') is part of the syntax, not a definition.
#
# This file is part of the 'OrthoDocs' (ODOX) project.
#
# Copyright © 2026, Giampiero Gabbiani
#
# SPDX-License-Identifier: GPL-3.0-or-later

import argparse
import math
import pathlib
import re
import subprocess
import sys

REPOSITORY  = 'https://github.com/openscad/openscad.git'
ROOT        = pathlib.Path(__file__).resolve().parent.parent
# fewer registrations than this means the sources changed beyond what is read here
MINIMUM     = 60

class Builtin:
  def __init__(self, kind, name):
    self.kind         = kind      # 'function', 'module' or 'variable'
    self.name         = name
    self.forms        = []
    self.parameters   = []
    self.experimental = False
    self.replacement  = None      # deprecated modules only
    self.default      = 'undef'   # variables only

LEXER = re.compile(r"""
    (?P<space>\s+)
  | (?P<comment>//[^\n]*|/\*.*?\*/)
  | (?<!\w)R"(?P<delimiter>[^(\s]*)\((?P<raw>.*?)\)(?P=delimiter)"
  | "(?P<string>(?:[^"\\\n]|\\.)*)"
  | '(?:[^'\\\n]|\\.)*'
  | (?P<word>[A-Za-z_]\w*)
  | (?P<other>.)
""", re.S | re.X)
PAIRS = {'(': ')', '{': '}'}

def tokens(text, start):
  """
  the tokens of the C++ text from the bracket at text[start] to the one
  closing it, and the offset after it: (kind, value) with kind 'string',
  'word' or the character itself; comments and characters are skipped,
  string literals decoded
  """
  opening = text[start]
  depth, result = 0, []
  for match in LEXER.finditer(text, start):
    if match['raw'] is not None:
      result.append(('string', match['raw']))
    elif match['string'] is not None:
      result.append(('string', re.sub(r'\\(.)', r'\1', match['string'])))
    elif match['word']:
      result.append(('word', match['word']))
    elif match['other']:
      c = match['other']
      result.append((c, c))
      depth += c == opening
      depth -= c == PAIRS[opening]
      if depth == 0:
        return result, match.end()
  raise RuntimeError('unbalanced brackets')

def registration(text, start):
  """
  the Builtin registered by the Builtins::init( call whose '(' is at
  text[start], and the name of the C++ function implementing it
  """
  found, _ = tokens(text, start)
  words   = [v for k, v in found if k == 'word']
  kinds   = [w for w in words if w in ('BuiltinModule', 'BuiltinFunction')]
  if not found[1][0] == 'string' or len(kinds) != 1:
    raise RuntimeError('not a built-in registration')
  builtin = Builtin('module' if kinds[0] == 'BuiltinModule' else 'function', found[1][1])
  builtin.experimental = any(w.startswith('Experimental') for w in words)
  # the forms: the strings inside the initializer list, adjacent ones joined
  inside, previous = False, None
  for kind, value in found[2:]:
    if kind == '{':
      inside = True
    elif kind == '}':
      inside = False
    elif inside and kind == 'string':
      if previous == 'string':
        builtin.forms[-1] += value
      else:
        builtin.forms.append(value)
    previous = kind
  return builtin, words[words.index(kinds[0]) + 1]

def body(text, function):
  """the body of the C++ «function» defined in text, None if not found"""
  for call in re.finditer(r'(?<![\w:.>])' + re.escape(function) + r'\s*\(', text):
    _, end = tokens(text, call.end() - 1)
    after = re.match(r'\s*(?:const\s*)?\{', text[end:])
    if after:
      _, close = tokens(text, end + after.end() - 1)
      return text[end + after.end() - 1:close]
  return None

def parameters(text, function, depth=2):
  """
  the names passed to Parameters::parse() by the C++ «function» defined in
  text, or by a function of the same text it passes its arguments to: the
  positional ones, then the ones accepted only by name
  """
  code = body(text, function)
  if code is None:
    return []
  call = re.search(r'Parameters::parse\s*\(', code)
  if call:
    found, _ = tokens(code, call.end() - 1)
    groups, level = [], 0
    for kind, value in found:
      if kind == '{':
        level += 1
        if level == 1:
          groups.append([])
      elif kind == '}':
        level -= 1
      elif kind == 'string' and level == 1:
        groups[-1].append(value)
    return [n for group in groups[:2] for n in group if not n.startswith('$')]
  if depth:
    # i.e. 'return do_import(inst, std::move(arguments), …)'
    for callee in re.finditer(r'(?<![\w:.>])(\w+)\s*\(', code):
      args, _ = tokens(code, callee.end() - 1)
      if callee.group(1) != function and ('word', 'arguments') in args:
        found = parameters(text, callee.group(1), depth - 1)
        if found:
          return found
  return []

def number(text):
  """an OpenSCAD number from a C++ one"""
  value = float(text)
  return str(int(value)) if value.is_integer() else repr(value)

def variables(src):
  """the built-in variables with their default value, in order of definition"""
  result  = {}
  text    = (src/'core'/'Builtins.cc').read_text()
  body    = re.search(r'^Builtins::Builtins\(\)\s*\{(.*?)^\}', text, re.S | re.M)
  if not body:
    raise RuntimeError('Builtins constructor not found')
  body    = body.group(1)
  for name, value in re.findall(r'Assignment\(\s*"([^"]+)",\s*(.*?)\)\s*\)\s*;', body, re.S):
    variable = result.setdefault(name, Builtin('variable', name))
    literal  = re.fullmatch(r'std::make_shared<Literal>\(([^)]*)\)', value.strip())
    if literal:
      variable.default = number(literal.group(1)) if literal.group(1) else 'undef'
    elif re.fullmatch(r'\w+', value.strip()):
      # a vector built in the constructor: 'v->emplace_back(new Literal(0.0));'
      items = re.findall(re.escape(value.strip()) + r'->emplace_back\(new Literal\(([^)]+)\)\)', body)
      if not items:
        raise RuntimeError(f"default value of '{name}' not understood: {value}")
      variable.default = '[' + ', '.join(number(i) for i in items) + ']'
    else:
      raise RuntimeError(f"default value of '{name}' not understood: {value}")
  for path in sorted(src.rglob('*.cc')):
    text = path.read_text(errors='replace')
    for name, value in re.findall(r'set_variable\(\s*"([^"]+)",\s*([^)]*)', text):
      variable = result.setdefault(name, Builtin('variable', name))
      if value.strip() == 'M_PI':
        variable.default = repr(math.pi)
    for name in re.findall(r'parameters\["(\$\w+)"\]', text):
      result.setdefault(name, Builtin('variable', name))
  return list(result.values())

def keywords(src):
  """the OpenSCAD keywords, from the lexer"""
  text = (src/'core'/'lexer.l').read_text()
  return set(re.findall(r'^"([a-z_]+)"\s+return\s+TOK_', text, re.M))

def builtins(src, minimum=MINIMUM):
  """the built-in variables, then the functions and modules"""
  reserved, result = keywords(src), {}
  for path in sorted(src.rglob('*.cc')):
    text = path.read_text(errors='replace')
    # not the definitions: 'void Builtins::init(const std::string& name, …)'
    for call in re.finditer(r'(?<![\w:])(?<!void )Builtins::init\s*\(', text):
      try:
        builtin, function = registration(text, call.end() - 1)
        builtin.parameters = parameters(text, function)
      except RuntimeError as error:
        line = text.count('\n', 0, call.start()) + 1
        raise RuntimeError(f'{path}:{line}: {error}')
      if builtin.name not in reserved:
        result[(builtin.kind, builtin.name)] = builtin
  if len(result) < minimum:
    raise RuntimeError(f'only {len(result)} built-in functions and modules found')
  deprecations(src, result)
  ordered = sorted(result.values(), key=lambda b: (b.kind != 'function', b.name))
  return variables(src) + ordered

def deprecations(src, found):
  """marks the deprecated modules among found, keyed by (kind, name)"""
  for path in sorted(src.rglob('*.cc')):
    text = path.read_text(errors='replace')
    for name, replacement in re.findall(r'deprecations\.emplace\(\s*"([^"]+)",\s*"([^"]*)"\s*\)', text):
      if ('module', name) in found:
        found[('module', name)].replacement = replacement
      else:
        print(f"builtins.py: warning: '{name}' is deprecated, but no module has that name: ignored", file=sys.stderr)

def comment(text):
  """text safe inside a /*! … */ block"""
  return text.replace('*/', '*∕')

def render(builtins):
  lines = [
    '/*!',
    ' * OpenSCAD built-ins, generated by bin/builtins.py from the OpenSCAD',
    ' * sources: do not edit, run the \'builtins\' target.',
    ' *',
    ' * This file is part of the \'OrthoDocs\' (ODOX) project.',
    ' *',
    ' * SPDX-License-Identifier: GPL-3.0-or-later',
    ' */',
    '',
  ]
  for builtin in builtins:
    if builtin.kind == 'variable':
      lines.append(f'{builtin.name} = {builtin.default};')
      continue
    annotation = []
    if builtin.replacement is not None:
      # the same words of the OpenSCAD warning
      annotation += [f' * Deprecated: use {comment(builtin.replacement)} instead.', ' *']
    if builtin.experimental:
      annotation += [' * Experimental.', ' *']
    # 'union()' or 'group' tell nothing more than the definition
    forms = [f for f in builtin.forms if f not in (builtin.name, builtin.name + '()')]
    annotation += [' * - `' + comment(form) + '`' for form in forms]
    if annotation:
      lines += ['', '/*!'] + annotation + [' */']
    else:
      lines.append('')
    if builtin.kind == 'function':
      lines.append(f'function {builtin.name}({", ".join(builtin.parameters)}) = undef;')
    else:
      lines.append(f'module {builtin.name}({", ".join(builtin.parameters)}) {{}}')
  return '\n'.join(lines) + '\n'

def fetch(directory):
  """creates or updates directory as a shallow sparse clone of OpenSCAD 'src'"""
  def git(*args):
    subprocess.run(['git', '-C', str(directory), *args], check=True)
  if not (directory/'.git').exists():
    directory.mkdir(parents=True, exist_ok=True)
    git('clone', '--quiet', '--depth', '1', '--filter=blob:none', '--sparse', REPOSITORY, '.')
    git('sparse-checkout', 'set', 'src')
  else:
    git('fetch', '--quiet', '--depth', '1', 'origin', 'master')
    git('reset', '--quiet', '--hard', 'FETCH_HEAD')

def main():
  parser = argparse.ArgumentParser(description='OpenSCAD built-ins from the OpenSCAD sources')
  parser.add_argument('--openscad', required=True, type=pathlib.Path, help='OpenSCAD source tree')
  parser.add_argument('--fetch', action='store_true', help='clone or update the source tree first')
  parser.add_argument('--out', type=pathlib.Path, default=ROOT/'lsp'/'builtins'/'builtins.scad')
  parser.add_argument('--minimum', type=int, default=MINIMUM, help='fewest functions and modules expected (tests)')
  args = parser.parse_args()

  if args.fetch:
    fetch(args.openscad)
  found = builtins(args.openscad/'src', args.minimum)
  args.out.parent.mkdir(parents=True, exist_ok=True)
  args.out.write_text(render(found))
  print(f'{len(found)} built-ins written to {args.out}')

if __name__ == '__main__':
  try:
    main()
  except (RuntimeError, OSError, subprocess.CalledProcessError) as error:
    print(f'builtins.py: {error}', file=sys.stderr)
    sys.exit(1)
