/*
 * OpenSCAD lexer grammar.
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2022, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

lexer grammar SCADLexer;

channels {
	// SPACES,
	COMMENTS
}

DOT					: '.';
COLON           	: ':';
SEMI       			: ';';
LEFT_BRACE			: '{';
RIGHT_BRACE			: '}';
LEFT_PAREN  		: '(';
RIGHT_PAREN			: ')';
LEFT_BRACKET 		: '[';
RIGHT_BRACKET		: ']';
COMMA           	: ',';
ASSIGN           	: '=';
NOT					: '!';
QUESTION    		: '?';
HASH 				: '#';
QUOTE				: '"';
MINUS            	: '-';
PLUS             	: '+';
DIV            		: '/';
MOD          		: '%';
GREATER        		: '>';
LESS          		: '<';
STAR             	: '*';
UNDERSCORE			: '_';
SPECIAL				: '$';
CIRCUMFLEX			: '^';

ASSERT				: 'assert';
EACH				: 'each';
ECHO				: 'echo';
LET					: 'let';
FOR					: 'for';
INT_FOR				: 'intersection_for';
IF					: 'if';
ELSE				: 'else';
FUNCTION			: 'function';
MODULE				: 'module';
// 'include' and 'use' switch to PATH mode, where '<...>' is a file path
INCLUDE				: 'include'	-> pushMode(PATH);
USE     			: 'use'		-> pushMode(PATH);
TRUE    			: 'true';
FALSE   			: 'false';
UNDEF   			: 'undef';

GE					: '>=';
EQ					: '==';
NE					: '!=';
LE					: '<=';
AND					: '&&';
OR					: '||';
// bitwise operators (OpenSCAD 2026.11)
LSH					: '<<';
RSH					: '>>';
BIT_OR				: '|';
BIT_AND				: '&';
TILDE				: '~';

MODIFIER		: '%'| '#'| '!'| '*';

BLOCK_COMMENT	: '/*' .*? '*/' 	-> channel(COMMENTS);
LINE_COMMENT	: '//' ~[\r\n]*		-> channel(COMMENTS);

WS: [ \t]+ 							-> skip;
NL: ( '\r' '\n'? | '\n') 			-> skip;

// NUMBER MUST precede ID: '123' and '0xff' match both with the same length
NUMBER
	: '0x' H+					// hexadecimal (OpenSCAD 2026.11)
	| D+ E?
	| D* DOT D+ E?
	| D+ DOT D* E?
	;

// Unicode identifiers (OpenSCAD 2026.11): UAX #31 with '$' and '_' as starters.
// Identifiers starting with a digit are deprecated but still accepted.
ID
	: [$_\p{XID_Start}] [\p{XID_Continue}]*
	| D [\p{XID_Continue}]*
	;

DOT_INDEXING	: DOT [xyz];

fragment ALPHA: [a-zA-Z];
fragment NONDIGIT: [a-zA-Z_];

fragment D: [0-9];
fragment E: [Ee][+-]? D+;
fragment H: [0-9a-fA-F];

// as OpenSCAD: new lines allowed, any escape sequence (\n, \x41, \U01F600,
// backslash + new line, undefined ones too) and any Unicode character
STRING: QUOTE ( '\\' . | ~["\\] )* QUOTE;

// these definition MUST be kept at bottom because unused
CHILDREN:	'children';
PROJECTION:	'projection';
RESIZE:		'resize';

// include/use path: any character but tab, new line and '>' (as OpenSCAD)
mode PATH;
PATH_WS		: [ \t\r\n]+					-> skip;
FILE		: '<' ~[\t\r\n>]* '>'		-> popMode;
PATH_ERROR	: .							-> popMode;
