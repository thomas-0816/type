#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "type_internal.h"

ZEND_DECLARE_MODULE_GLOBALS(type)

/* -------------------------------------------------------------------------
 * Attribute classes
 * ------------------------------------------------------------------------- */

static zend_class_entry *php_type_ce;
static zend_class_entry *php_type_return_ce;

ZEND_BEGIN_ARG_INFO_EX(arginfo_type_construct, 0, 0, 0)
    ZEND_ARG_VARIADIC_INFO(0, types)
ZEND_END_ARG_INFO()

PHP_METHOD(Type, __construct)
{
    (void)return_value;
    (void)execute_data;
}

PHP_METHOD(TypeReturn, __construct)
{
    (void)return_value;
    (void)execute_data;
}

static const zend_function_entry php_type_methods[] = {
    PHP_ME(Type, __construct, arginfo_type_construct, ZEND_ACC_PUBLIC)
    PHP_FE_END
};

static const zend_function_entry php_type_return_methods[] = {
    PHP_ME(TypeReturn, __construct, arginfo_type_construct, ZEND_ACC_PUBLIC)
    PHP_FE_END
};

/* -------------------------------------------------------------------------
 * Module lifecycle
 * ------------------------------------------------------------------------- */

static PHP_GINIT_FUNCTION(type)
{
    memset(type_globals, 0, sizeof(*type_globals));
}

PHP_MINIT_FUNCTION(type)
{
    zend_class_entry ce;

    INIT_CLASS_ENTRY(ce, "Type", php_type_methods);
    php_type_ce = zend_register_internal_class(&ce);
    zend_internal_attribute_register(php_type_ce,
        ZEND_ATTRIBUTE_TARGET_PROPERTY |
        ZEND_ATTRIBUTE_TARGET_PARAMETER |
        ZEND_ATTRIBUTE_TARGET_FUNCTION |
        ZEND_ATTRIBUTE_TARGET_METHOD |
        ZEND_ATTRIBUTE_IS_REPEATABLE);

    INIT_CLASS_ENTRY(ce, "TypeReturn", php_type_return_methods);
    php_type_return_ce = zend_register_internal_class(&ce);
    zend_internal_attribute_register(php_type_return_ce,
        ZEND_ATTRIBUTE_TARGET_FUNCTION |
        ZEND_ATTRIBUTE_TARGET_METHOD |
        ZEND_ATTRIBUTE_IS_REPEATABLE);

    zend_set_user_opcode_handler(ZEND_ASSIGN_OBJ, php_type_op_assign_obj);
    zend_set_user_opcode_handler(ZEND_ASSIGN_OBJ_REF, php_type_op_assign_obj_ref);
    zend_set_user_opcode_handler(ZEND_ASSIGN_OBJ_OP, php_type_op_assign_obj_op);
    zend_set_user_opcode_handler(ZEND_ASSIGN_DIM, php_type_op_assign_dim);
    zend_set_user_opcode_handler(ZEND_ASSIGN_DIM_OP, php_type_op_assign_dim_op);
    zend_set_user_opcode_handler(ZEND_FETCH_OBJ_W, php_type_op_fetch_obj_w);
    zend_set_user_opcode_handler(ZEND_FETCH_OBJ_RW, php_type_op_fetch_obj_w);
    zend_set_user_opcode_handler(ZEND_FETCH_DIM_W, php_type_op_fetch_dim_w);
    zend_set_user_opcode_handler(ZEND_FETCH_DIM_RW, php_type_op_fetch_dim_w);
    zend_set_user_opcode_handler(ZEND_ASSIGN_REF, php_type_op_assign_ref);
    zend_set_user_opcode_handler(ZEND_SEND_REF, php_type_op_forbid_ref);
    zend_set_user_opcode_handler(ZEND_RETURN_BY_REF, php_type_op_forbid_ref);
    zend_set_user_opcode_handler(ZEND_FE_RESET_RW, php_type_op_forbid_ref);
    zend_set_user_opcode_handler(ZEND_MAKE_REF, php_type_op_forbid_ref);
    zend_set_user_opcode_handler(ZEND_INIT_ARRAY, php_type_op_array_element);
    zend_set_user_opcode_handler(ZEND_ADD_ARRAY_ELEMENT, php_type_op_array_element);
    zend_set_user_opcode_handler(ZEND_FETCH_OBJ_FUNC_ARG, php_type_op_fetch_obj_func_arg);
    zend_set_user_opcode_handler(ZEND_FETCH_DIM_FUNC_ARG, php_type_op_fetch_dim_func_arg);
    zend_set_user_opcode_handler(ZEND_FREE, php_type_op_clear_slot);
    zend_set_user_opcode_handler(ZEND_COPY_TMP, php_type_op_clear_slot);
    zend_set_user_opcode_handler(ZEND_PRE_INC, php_type_op_unary);
    zend_set_user_opcode_handler(ZEND_PRE_DEC, php_type_op_unary);
    zend_set_user_opcode_handler(ZEND_POST_INC, php_type_op_unary);
    zend_set_user_opcode_handler(ZEND_POST_DEC, php_type_op_unary);
    zend_set_user_opcode_handler(ZEND_PRE_INC_OBJ, php_type_op_unary_obj);
    zend_set_user_opcode_handler(ZEND_PRE_DEC_OBJ, php_type_op_unary_obj);
    zend_set_user_opcode_handler(ZEND_POST_INC_OBJ, php_type_op_unary_obj);
    zend_set_user_opcode_handler(ZEND_POST_DEC_OBJ, php_type_op_unary_obj);

    zend_observer_fcall_register(php_type_observer_init);

    return SUCCESS;
}

PHP_RINIT_FUNCTION(type)
{
#if defined(ZTS) && defined(COMPILE_DL_TYPE)
    ZEND_TSRMLS_CACHE_UPDATE();
#endif
    zend_hash_init(&TYPEG(type_cache), 64, NULL, php_type_compiled_dtor, 0);
    zend_hash_init(&TYPEG(prop_cache), 32, NULL, php_prop_rule_dtor, 0);
    zend_hash_init(&TYPEG(temp_props), 32, NULL, php_temp_prop_dtor, 0);
    TYPEG(caches_initialized) = true;
    TYPEG(cache_hits) = 0;
    TYPEG(cache_misses) = 0;
    TYPEG(prop_cache_hits) = 0;
    TYPEG(prop_cache_misses) = 0;
    return SUCCESS;
}

PHP_RSHUTDOWN_FUNCTION(type)
{
    TYPEG(caches_initialized) = false;
    zend_hash_destroy(&TYPEG(temp_props));
    zend_hash_destroy(&TYPEG(prop_cache));
    zend_hash_destroy(&TYPEG(type_cache));
    return SUCCESS;
}

PHP_MINFO_FUNCTION(type)
{
    php_info_print_table_start();
    php_info_print_table_header(2, "Type attribute support", "enabled");
    php_info_print_table_row(2, "Version", PHP_TYPE_VERSION);
    php_info_print_table_end();
}

ZEND_BEGIN_ARG_INFO_EX(arginfo_type_cache_stats, 0, 0, 0)
ZEND_END_ARG_INFO()

PHP_FUNCTION(type_cache_stats)
{
    if (zend_parse_parameters_none() == FAILURE) {
        return;
    }

    array_init(return_value);
    if (!TYPEG(caches_initialized)) {
        return;
    }

    add_assoc_long(return_value, "hits", (zend_long)TYPEG(cache_hits));
    add_assoc_long(return_value, "misses", (zend_long)TYPEG(cache_misses));
    add_assoc_long(return_value, "type_entries", (zend_long)zend_hash_num_elements(&TYPEG(type_cache)));
    add_assoc_long(return_value, "property_cache_hits", (zend_long)TYPEG(prop_cache_hits));
    add_assoc_long(return_value, "property_cache_misses", (zend_long)TYPEG(prop_cache_misses));
    add_assoc_long(return_value, "property_entries", (zend_long)zend_hash_num_elements(&TYPEG(prop_cache)));
    add_assoc_long(return_value, "pending_property_paths", (zend_long)zend_hash_num_elements(&TYPEG(temp_props)));
}

static const zend_function_entry type_functions[] = {
    PHP_FE(type_cache_stats, arginfo_type_cache_stats)
    PHP_FE_END
};

zend_module_entry type_module_entry = {
    STANDARD_MODULE_HEADER,
    "type",
    type_functions,
    PHP_MINIT(type),
    NULL,
    PHP_RINIT(type),
    PHP_RSHUTDOWN(type),
    PHP_MINFO(type),
    PHP_TYPE_VERSION,
    PHP_MODULE_GLOBALS(type),
    PHP_GINIT(type),
    NULL,
    NULL,
    STANDARD_MODULE_PROPERTIES_EX
};

#ifdef COMPILE_DL_TYPE
#ifdef ZTS
ZEND_TSRMLS_CACHE_DEFINE()
#endif
ZEND_GET_MODULE(type)
#endif
