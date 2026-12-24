#include "type_internal.h"

/* Request-local type expression cache. */

php_type_compiled *php_type_get_compiled_miss(zend_string *expr)
{
    TYPEG(cache_misses)++;

    php_type_node *node = php_type_parse(expr);
    if (!node) {
        return NULL;
    }

    php_type_compiled *compiled = emalloc(sizeof(php_type_compiled));
    compiled->expr = zend_string_copy(expr);
    compiled->node = node;

    zend_hash_str_update_ptr(&TYPEG(type_cache),
        ZSTR_VAL(expr), ZSTR_LEN(expr), compiled);
    return compiled;
}
