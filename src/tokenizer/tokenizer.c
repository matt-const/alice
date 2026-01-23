// (C) Copyright 2025 Matyas Constans
// Licensed under the MIT License (https://opensource.org/license/mit/)

fn_internal void tk_tokenizer_init(TK_Tokenizer *tk, Str text) {
  zero_fill(tk);
  tk->text  = text;
  tk->at    = 0;
}

fn_internal U08 tk_peek(TK_Tokenizer *tk, U32 offset) {
  U08 result = 0;
  if (tk->at + offset < tk->text.len) {
    result = tk->text.txt[tk->at + offset];
  }

  return result;
}

fn_internal B32 tk_peek_match(TK_Tokenizer *tk, Str match) {
  B32 result = 0;

  U64 match_start = tk->at;
  U64 match_end   = tk->at + match.len;

  if (match_end < tk->text.len) {
    result = str_equals(str_slice(tk->text, match_start, match_end - match_start), match);
  }

  return result;
}

fn_internal void tk_skip_whitespace(TK_Tokenizer *tk) {
  while (char_is_whitespace(tk_peek(tk, 0))) {
    tk->at += 1;
  }
}

fn_internal void tk_skip_line(TK_Tokenizer *tk) {
  for (;;) {
    U08 c = tk_peek(tk, 0);
    if (char_is_linefeed(c) || c == 0) break;
    tk->at += 1;
  }
}

fn_internal TK_Token tk_tokenizer_next(TK_Tokenizer *tk) {
  TK_Token token = {
    .type = TK_Type_Invalid
  };

  tk_skip_whitespace(tk);

  U64 token_start = tk->at;
  U08 c = tk_peek(tk, 0);  

  // NOTE(cmat): End of stream.
  if (c == 0) {
    token.type = TK_Type_End_Of_Stream;

  // NOTE(cmat): Single-line comment.
  } else if (c == '/' && tk_peek(tk, 1) == '/') {
    tk->at += 2;

    token.type = TK_Type_Comment_Line;
    tk_skip_line(tk);

  // NOTE(cmat): Multi-line nested comments.
  } else if (c == '/' && tk_peek(tk, 1) == '*') {
    tk->at += 2;
    token.type = TK_Type_Comment_Multi;

    U32 depth = 1;
    for (;;) {
      c = tk_peek(tk, 0);
      if (c == 0) {
        log_fatal("unclosed comment");
        break;
      } else if (c == '/' && tk_peek(tk, 1) == '*') { 
        tk->at += 2;
        depth += 1;
      } else if (c == '*' && tk_peek(tk, 1) == '/') {
        tk->at += 2;
        depth -= 1;
      }

      if (depth <= 0) {
        break;
      }

      tk->at += 1;
    }

  // NOTE(cmat): Character literals
  } else if (c == '\'') {
    tk->at += 1;
    token.type = TK_Type_Literal_Character;

    c = tk_peek(tk, 0);

    if (c == '\'') {
      log_fatal("empty character literal");
    } else {
      tk->at += 1;
      c = tk_peek(tk, 0);
      if (c != '\'') {
        log_fatal("unclosed character literal");
      } else  {
        tk->at += 1;
      }
    }

  // NOTE(cmat): String literals
  } else if (c == '"') {
    tk->at += 1;
    token.type = TK_Type_Literal_String;

    for (;;){
      c = tk_peek(tk, 0);
      if (c == 0) {
        log_fatal("unclosed string literal");
        break;
      }

      if (c == '"') {
        tk->at += 1;
        break;
      }

      tk->at += 1;
    }

  // NOTE(cmat): Identifier.
  } else if (char_is_alpha(c) || c == '_') {
    tk->at += 1;
    token.type = TK_Type_Identifier;

    for (;;) {
      c = tk_peek(tk, 0);
      if (!(char_is_alpha(c) || char_is_number(c) || c == '_')) {
        break;
      }

      tk->at += 1;
    }

  // NOTE(cmat): Fixed-length tokens.
  } else {
    For_U32 (it, sarray_len(TK_Token_Type_Fixed_Str_List)) {

      TK_Type type      = TK_Type_Fixed_First + it;
      Str     type_str  = TK_Token_Type_Fixed_Str_List[it];

      if (tk_peek_match(tk, type_str)) {
        tk->at += type_str.len;
        token.type = type;
        break;
      }
    }
  }

  U64 token_end = u32_min(tk->at, tk->text.len);
  token.text = str_slice(tk->text, token_start, token_end - token_start);

  return token;
}

