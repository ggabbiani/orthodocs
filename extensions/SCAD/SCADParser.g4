/*
 * OpenSCAD parser grammar.
 *
 * This file is part of the 'OrthoDocs' (ODOX) project.
 *
 * Copyright © 2022, Giampiero Gabbiani (giampiero@gabbiani.org)
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

parser grammar SCADParser;

options {
    tokenVocab = SCADLexer;
}

/*
 * 'use' only at file level, as in OpenSCAD
 */
pkg: (use | stat)* EOF;

/*
 * 'include' is lexical in OpenSCAD: valid anywhere
 */
stat
	: incl								# statIncl
	| assignment SEMI					# statAssign
	| function_def SEMI					# statFuncDef
	| module_def						# statModDef
	| block								# statBlock
	| ('%'|'#'|'!'|'*')* module_inst	# statModInst
	| SEMI								# statEmpty
	;

assignment	: ID ASSIGN expr;

indexing	: '[' expr ']';

if_stat			: IF '(' expr ')' child (ELSE child)?;

expr
	: TRUE
	| FALSE
	| UNDEF
	| NUMBER
	| STRING
	| lookup
	| vector
	| expr '+'	expr
	| expr '-' 	expr
	| expr '*' 	expr
	| expr '/' 	expr
	| expr '%' 	expr
	| expr '^' 	expr
	| expr ('<<'|'>>') expr			// bitwise operators (OpenSCAD 2026.11)
	| expr '&' expr
	| expr '|' expr
	| expr '>=' expr
	| expr '>' 	expr
	| expr '==' expr
	| expr '!=' expr
	| expr '<=' expr
	| expr '<' 	expr
	| expr '&&' expr
	| expr '||' expr
	| '!' expr
	| '~' expr
	| '+' expr
	| '-' expr
	| expr '?' expr ':' expr
	| expr indexing
	| expr DOT_INDEXING
	| '(' expr ')'
	| let_clause expr
	| function_call
	| function_literal
	| special_function_call expr?
	;

special_function_call
	: echo_function_call
	| assert_function_call
	;
echo_function_call	: ECHO 		'(' arguments? ')';
assert_function_call: ASSERT	'(' argument (',' argument)? ')';

module_def
	: MODULE ID '(' parameter* ')' stat;

/*
 * a block as statement: it creates no scope, its definitions belong to the
 * enclosing one (but the body of a module definition)
 */
block: '{' stat* '}';

/*
 * 'for', 'let', 'assert', 'echo' and 'each' are ordinary module ids for
 * OpenSCAD, with any argument
 */
module_inst
	: module_id '(' arguments? ')' child
	| if_stat
	;
module_id: ID | FOR | LET | ASSERT | ECHO | EACH;

/*
 * the child of a module instantiation or of an if/else branch: no definitions.
 * An 'include' is accepted, its file is not known here: OpenSCAD accepts it
 * when the included text is a valid child.
 */
child
	: SEMI
	| child_block
	| incl
	| ('%'|'#'|'!'|'*')* module_inst
	;

/*
 * the scope of a module instantiation: children and assignments only
 */
child_block: '{' (assignment SEMI | child)* '}';

function_def	: FUNCTION ID '(' parameter* ')' ASSIGN expr;
/*
 * The definition rule for formal parameters in module / function calls
 * **IS HUGLY BUT MANDATORY** in order to capture annotations in both
 * 'directions' (i.e. in both --orthodox and --unorthodox mode).
 *
 * See also [ANTLR 4 - How to access hidden comment channel from custom listener?](https://stackoverflow.com/questions/34730162/antlr-4-how-to-access-hidden-comment-channel-from-custom-listener)
 * for an interesting example of how to browse all the token in a buffered
 * stream.
 *
 * The real problem is the implementation of the
 * antlr4::BufferedTokenStream::getHiddenTokensTo(Left|Right) function, whose
 * exact behaviour is the following:
 *
 * Collect all hidden tokens (i.e. any off-default channel) to the right / left
 * of the token index passed as argument, until one of the following conditions
 * is met:
 *
 *	- a token is present on the DEFAULT_TOKEN_CHANNEL
 *  - we arrive to the EOF.
 */
parameter		: (lookup | assignment) COMMA?;

function_literal: FUNCTION '(' arguments? ')' expr;

incl: INCLUDE FILE;
use	: USE FILE;

function_call: ID '(' arguments? ')';

arguments: argument (COMMA argument)*;
argument: expr | assignment;

/*
 * list comprehension: only as vector element, as in OpenSCAD
 */

list_comprehension_elements
	: let_clause list_comprehension_elements_p
	| EACH vector_element
	| for_clause vector_element
	| if_clause vector_element (ELSE vector_element)?
	;

list_comprehension_elements_p
	: list_comprehension_elements
	| '(' list_comprehension_elements ')'
	;

let_clause
	: LET 	'(' assignments? ')';
for_clause
	: FOR 	'(' for_styles 		')';
if_clause
	: IF	'(' expr 			')';

for_styles
	: assignments								# style_scad
	| assignments? SEMI expr SEMI assignments?	# style_c
	;

// end of list comprehension

assignments	:	assignment (COMMA assignment)*;
lookup		:	ID;

/*
 * vectors and ranges, as in OpenSCAD: once the first element is read, the
 * next token tells a range (':') from a vector (',' or ']'); a list
 * comprehension can't start a range
 */
vector
	: '[' ']'
	| '[' expr (range_tail | vector_tail) ']'
	| '[' list_comprehension_elements_p vector_tail ']'
	;

range_tail: COLON expr (COLON expr)?;

vector_tail: (COMMA vector_element)* COMMA?;

vector_element
	: list_comprehension_elements_p
	| expr
	;

