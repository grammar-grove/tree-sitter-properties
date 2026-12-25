/**
 * @file Java properties grammar for tree-sitter
 * @author ObserverOfTime
 * @license MIT
 */

/// <reference types="tree-sitter-cli/dsl" />
// @ts-check

module.exports = grammar({
  name: "properties",

  extras: (_) => [],

  // "${" and "[" come from the scanner only when something closes them; otherwise they are plain characters.
  externals: ($) => [$._eof, $._substitution_start, $._index_start, $._key_dollar],

  rules: {
    file: ($) => repeat(seq(repeat($._gap), optional(choice($.property, $.comment)), choice($._eol, $._eof))),

    property: ($) =>
      prec.left(
        1,
        seq(
          choice(seq(alias($._property_key, $.key), repeat($._gap), optional(choice("=", ":"))), choice("=", ":")),
          repeat($._gap),
          optional($.value),
        ),
      ),

    // A "$" that touches a property's key is part of it, not the start of its value.
    _property_key: ($) => prec.right(seq($._key_part, repeat(choice($._key_part, $._continuation, $._key_dollar)))),

    key: ($) => prec.right(seq($._key_part, repeat(choice($._key_part, $._continuation)))),

    _key_part: ($) => choice(".", $._char, $.escape, $._index),

    _index: ($) => seq(alias($._index_start, "["), alias(repeat($._char), $.index), "]"),

    // A continuation before the value belongs to the space around the separator.
    value: ($) => prec.right(seq($._value_part, repeat(choice($._value_part, $._continuation)))),

    _value_part: ($) => choice($._char, $.escape, $.substitution),

    substitution: ($) =>
      seq(
        alias($._substitution_start, "${"),
        repeat1(choice($.key, $.substitution)),
        optional(choice($._default, $._secret)),
        "}",
      ),

    _default: ($) => seq(":", optional(field("default", alias($._content, $.default)))),

    _secret: ($) => seq("::", optional(alias($._content, $.secret))),

    _content: ($) => prec.right(repeat1(choice($._char, $.escape, $.substitution, $._continuation))),

    escape: (_) => choice(/\\[^\r\n]/, /\\u[0-9a-fA-F]{4}/),

    // A backslash at the end of a line, or of the file, and the indentation of the line it joins.
    _continuation: (_) => alias(token(/\\((\r\n|\r|\n)[ \t\f]*)?/), "\\"),

    comment: (_) => /[#!][^\r\n]*/,

    _gap: ($) => choice($._space, $._continuation),

    _space: (_) => /[ \t\f]/,

    _char: (_) => prec(-1, /[^\r\n]/),

    _eol: (_) => /\r\n|\r|\n/,
  },
});
