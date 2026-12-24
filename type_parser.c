#include "type_internal.h"

/* Type expression parser. */

/* -------------------------------------------------------------------------
 * Type expression parser
 * ------------------------------------------------------------------------- */

typedef struct {
    const char *p;
    const char *end;
    zend_string *expr;
    bool failed;
} php_type_parser;

static php_type_node *php_type_parse_union(php_type_parser *parser);

static void php_type_parse_error(php_type_parser *parser, const char *message)
{
    if (!parser->failed) {
        parser->failed = true;
        zend_throw_error(NULL,
            "Invalid type expression \"%s\": %s at offset %zu",
            ZSTR_VAL(parser->expr), message,
            (size_t)(parser->p - ZSTR_VAL(parser->expr)));
    }
}

static inline void php_type_skip_ws(php_type_parser *parser)
{
    while (parser->p < parser->end &&
           (*parser->p == ' ' || *parser->p == '\t' || *parser->p == '\n' || *parser->p == '\r')) {
        parser->p++;
    }
}

static inline php_type_node *php_type_node_new(uint8_t kind)
{
    php_type_node *node = ecalloc(1, sizeof(php_type_node));
    node->kind = kind;
    return node;
}

static inline php_type_node *php_type_union_with_null(php_type_node *inner)
{
    php_type_node *null_node = php_type_node_new(PHP_TYPE_KIND_NAMED);
    null_node->builtin = PHP_TYPE_BUILTIN_NULL;

    php_type_node *union_node = php_type_node_new(PHP_TYPE_KIND_UNION);
    union_node->count = 2;
    union_node->children = safe_emalloc(2, sizeof(php_type_node *), 0);
    union_node->children[0] = inner;
    union_node->children[1] = null_node;
    return union_node;
}

static php_type_node *php_type_parse_string_literal(php_type_parser *parser)
{
    char quote = *parser->p++;
    smart_str buf = {0};
    bool terminated = false;

    while (parser->p < parser->end) {
        char c = *parser->p++;
        if (c == quote) {
            terminated = true;
            break;
        }
        if (c == '\\' && parser->p < parser->end) {
            char escaped = *parser->p;
            if (escaped == quote || escaped == '\\') {
                parser->p++;
                c = escaped;
            }
        }
        smart_str_appendc(&buf, c);
    }

    if (!terminated) {
        smart_str_free(&buf);
        php_type_parse_error(parser, "unterminated string literal");
        return NULL;
    }

    php_type_node *node = php_type_node_new(PHP_TYPE_KIND_NAMED);
    node->builtin = PHP_TYPE_BUILTIN_LITERAL;
    node->name = smart_str_extract(&buf);
    return node;
}

static php_type_node *php_type_parse_primary(php_type_parser *parser)
{
    php_type_skip_ws(parser);
    if (parser->p >= parser->end) {
        php_type_parse_error(parser, "expected a type");
        return NULL;
    }

    if (*parser->p == '?') {
        parser->p++;
        php_type_node *inner = php_type_parse_primary(parser);
        if (!inner) {
            return NULL;
        }
        return php_type_union_with_null(inner);
    }

    if (*parser->p == '(') {
        parser->p++;
        php_type_node *inner = php_type_parse_union(parser);
        if (!inner) {
            return NULL;
        }
        php_type_skip_ws(parser);
        if (parser->p >= parser->end || *parser->p != ')') {
            php_type_node_free(inner);
            php_type_parse_error(parser, "expected ')'");
            return NULL;
        }
        parser->p++;
        return inner;
    }

    if (*parser->p == '"' || *parser->p == '\'') {
        return php_type_parse_string_literal(parser);
    }

    const char *start = parser->p;
    while (parser->p < parser->end) {
        unsigned char c = (unsigned char)*parser->p;
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '_' || c == '\\' ||
            c == '-' || c >= 0x80) {
            parser->p++;
        } else {
            break;
        }
    }

    if (parser->p == start) {
        php_type_parse_error(parser, "expected a type name");
        return NULL;
    }

    zend_string *raw = zend_string_init(start, parser->p - start, 0);
    zend_string *lc = zend_string_tolower(raw);
    zend_string_release(raw);

    php_type_node *node = php_type_node_new(PHP_TYPE_KIND_NAMED);
    node->builtin = PHP_TYPE_BUILTIN_CLASS;

    if (zend_string_equals_literal(lc, "int") || zend_string_equals_literal(lc, "integer")) {
        node->builtin = PHP_TYPE_BUILTIN_INT;
    } else if (zend_string_equals_literal(lc, "float") ||
               zend_string_equals_literal(lc, "double")) {
        node->builtin = PHP_TYPE_BUILTIN_FLOAT;
    } else if (zend_string_equals_literal(lc, "string")) {
        node->builtin = PHP_TYPE_BUILTIN_STRING;
    } else if (zend_string_equals_literal(lc, "bool") ||
               zend_string_equals_literal(lc, "boolean")) {
        node->builtin = PHP_TYPE_BUILTIN_BOOL;
    } else if (zend_string_equals_literal(lc, "true")) {
        node->builtin = PHP_TYPE_BUILTIN_TRUE;
    } else if (zend_string_equals_literal(lc, "false")) {
        node->builtin = PHP_TYPE_BUILTIN_FALSE;
    } else if (zend_string_equals_literal(lc, "null")) {
        node->builtin = PHP_TYPE_BUILTIN_NULL;
    } else if (zend_string_equals_literal(lc, "void")) {
        node->builtin = PHP_TYPE_BUILTIN_VOID;
    } else if (zend_string_equals_literal(lc, "never")) {
        node->builtin = PHP_TYPE_BUILTIN_NEVER;
    } else if (zend_string_equals_literal(lc, "array")) {
        node->builtin = PHP_TYPE_BUILTIN_ARRAY;
    } else if (zend_string_equals_literal(lc, "object")) {
        node->builtin = PHP_TYPE_BUILTIN_OBJECT;
    } else if (zend_string_equals_literal(lc, "callable")) {
        node->builtin = PHP_TYPE_BUILTIN_CALLABLE;
    } else if (zend_string_equals_literal(lc, "iterable")) {
        node->builtin = PHP_TYPE_BUILTIN_ITERABLE;
    } else if (zend_string_equals_literal(lc, "mixed")) {
        node->builtin = PHP_TYPE_BUILTIN_MIXED;
    } else if (zend_string_equals_literal(lc, "resource")) {
        node->builtin = PHP_TYPE_BUILTIN_RESOURCE;
    } else if (zend_string_equals_literal(lc, "scalar")) {
        node->builtin = PHP_TYPE_BUILTIN_SCALAR;
    } else if (zend_string_equals_literal(lc, "numeric")) {
        node->builtin = PHP_TYPE_BUILTIN_NUMERIC;
    } else if (zend_string_equals_literal(lc, "positive-int")) {
        node->builtin = PHP_TYPE_BUILTIN_POSITIVE_INT;
    } else if (zend_string_equals_literal(lc, "negative-int")) {
        node->builtin = PHP_TYPE_BUILTIN_NEGATIVE_INT;
    } else if (zend_string_equals_literal(lc, "positive-float")) {
        node->builtin = PHP_TYPE_BUILTIN_POSITIVE_FLOAT;
    } else if (zend_string_equals_literal(lc, "negative-float")) {
        node->builtin = PHP_TYPE_BUILTIN_NEGATIVE_FLOAT;
    } else if (zend_string_equals_literal(lc, "finite-float")) {
        node->builtin = PHP_TYPE_BUILTIN_FINITE_FLOAT;
    } else if (zend_string_equals_literal(lc, "non-empty-string")) {
        node->builtin = PHP_TYPE_BUILTIN_NON_EMPTY_STRING;
    } else if (zend_string_equals_literal(lc, "class-string")) {
        node->builtin = PHP_TYPE_BUILTIN_CLASS_STRING;
    } else if (zend_string_equals_literal(lc, "array-key-int")) {
        node->builtin = PHP_TYPE_BUILTIN_ARRAY_KEY_INT;
    } else if (zend_string_equals_literal(lc, "array-key-string")) {
        node->builtin = PHP_TYPE_BUILTIN_ARRAY_KEY_STRING;
    } else if (zend_string_equals_literal(lc, "non-empty-array")) {
        node->builtin = PHP_TYPE_BUILTIN_NON_EMPTY_ARRAY;
    } else if (zend_string_equals_literal(lc, "self")) {
        node->builtin = PHP_TYPE_BUILTIN_SELF;
    } else if (zend_string_equals_literal(lc, "static")) {
        node->builtin = PHP_TYPE_BUILTIN_STATIC;
    } else if (zend_string_equals_literal(lc, "parent")) {
        node->builtin = PHP_TYPE_BUILTIN_PARENT;
    } else {
        node->builtin = PHP_TYPE_BUILTIN_CLASS;
        node->name = lc;
        return node;
    }

    zend_string_release(lc);
    return node;
}

static php_type_node *php_type_parse_postfix(php_type_parser *parser)
{
    php_type_node *node = php_type_parse_primary(parser);
    if (!node) {
        return NULL;
    }

    for (;;) {
        php_type_skip_ws(parser);
        if (parser->p >= parser->end || *parser->p != '[') {
            break;
        }
        parser->p++;
        php_type_skip_ws(parser);
        if (parser->p >= parser->end || *parser->p != ']') {
            php_type_node_free(node);
            php_type_parse_error(parser, "expected ']' after '['");
            return NULL;
        }
        parser->p++;

        php_type_node *array_node = php_type_node_new(PHP_TYPE_KIND_ARRAY);
        array_node->child = node;
        node = array_node;
    }

    return node;
}

static inline php_type_node *php_type_make_intersection(php_type_node *left, php_type_node *right)
{
    if (left->kind == PHP_TYPE_KIND_INTERSECTION) {
        left->children = safe_erealloc(left->children,
            left->count + 1, sizeof(php_type_node *), 0);
        left->children[left->count++] = right;
        return left;
    }

    php_type_node *node = php_type_node_new(PHP_TYPE_KIND_INTERSECTION);
    node->count = 2;
    node->children = safe_emalloc(2, sizeof(php_type_node *), 0);
    node->children[0] = left;
    node->children[1] = right;
    return node;
}

static php_type_node *php_type_parse_intersection(php_type_parser *parser)
{
    php_type_node *node = php_type_parse_postfix(parser);
    if (!node) {
        return NULL;
    }

    for (;;) {
        php_type_skip_ws(parser);
        if (parser->p >= parser->end || *parser->p != '&') {
            break;
        }
        parser->p++;
        php_type_node *right = php_type_parse_postfix(parser);
        if (!right) {
            php_type_node_free(node);
            return NULL;
        }
        node = php_type_make_intersection(node, right);
    }

    return node;
}

static inline php_type_node *php_type_make_union(php_type_node *left, php_type_node *right)
{
    if (left->kind == PHP_TYPE_KIND_UNION) {
        left->children = safe_erealloc(left->children,
            left->count + 1, sizeof(php_type_node *), 0);
        left->children[left->count++] = right;
        return left;
    }

    php_type_node *node = php_type_node_new(PHP_TYPE_KIND_UNION);
    node->count = 2;
    node->children = safe_emalloc(2, sizeof(php_type_node *), 0);
    node->children[0] = left;
    node->children[1] = right;
    return node;
}

static php_type_node *php_type_parse_union(php_type_parser *parser)
{
    php_type_node *node = php_type_parse_intersection(parser);
    if (!node) {
        return NULL;
    }

    for (;;) {
        php_type_skip_ws(parser);
        if (parser->p >= parser->end || *parser->p != '|') {
            break;
        }
        parser->p++;
        php_type_node *right = php_type_parse_intersection(parser);
        if (!right) {
            php_type_node_free(node);
            return NULL;
        }
        node = php_type_make_union(node, right);
    }

    return node;
}

php_type_node *php_type_parse(zend_string *expr)
{
    php_type_parser parser;
    parser.p = ZSTR_VAL(expr);
    parser.end = parser.p + ZSTR_LEN(expr);
    parser.expr = expr;
    parser.failed = false;

    php_type_node *node = php_type_parse_union(&parser);
    if (!node) {
        return NULL;
    }

    php_type_skip_ws(&parser);
    if (parser.p != parser.end) {
        php_type_node_free(node);
        php_type_parse_error(&parser, "unexpected trailing characters");
        return NULL;
    }

    return node;
}
