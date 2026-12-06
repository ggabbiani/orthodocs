/*
 * Language Server Protocol base transport implementation
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2026, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "transport.h"

#include <istream>
#include <ostream>
#include <stdexcept>
#include <string>

using namespace std;

namespace lsp {

optional<json> Transport::read() {
  size_t  length = 0;
  bool    found  = false;
  string  line;
  // header part: one field per line, terminated by an empty line
  while (getline(_in,line)) {
    if (!line.empty() && line.back()=='\r')
      line.pop_back();
    if (line.empty()) {
      if (!found)
        throw runtime_error("LSP message without Content-Length header");
      string content(length,'\0');
      if (!_in.read(content.data(),static_cast<streamsize>(length)))
        throw runtime_error("LSP message truncated");
      return json::parse(content);
    }
    static const string field{"Content-Length:"};
    if (line.compare(0,field.size(),field)==0) {
      length  = stoul(line.substr(field.size()));
      found   = true;
    }
  }
  if (found)
    throw runtime_error("LSP message truncated");
  return nullopt;
}

void Transport::write(const json &message) {
  const auto content = message.dump();
  _out << "Content-Length: " << content.size() << "\r\n\r\n" << content;
  _out.flush();
}

} // namespace lsp
