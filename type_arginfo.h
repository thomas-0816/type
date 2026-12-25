/* This is a generated file, edit type.stub.php instead.
 * Stub hash: 2795c0b94f936c64c7d13930999c538c35dbe986 */

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_type_cache_stats, 0, 0, IS_ARRAY, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_type_cache_clear, 0, 0, IS_VOID, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_INFO_EX(arginfo_class_Type___construct, 0, 0, 0)
	ZEND_ARG_VARIADIC_TYPE_INFO(0, types, IS_MIXED, 0)
ZEND_END_ARG_INFO()

#define arginfo_class_TypeReturn___construct arginfo_class_Type___construct

ZEND_FUNCTION(type_cache_stats);
ZEND_FUNCTION(type_cache_clear);
ZEND_METHOD(Type, __construct);
ZEND_METHOD(TypeReturn, __construct);

static const zend_function_entry ext_functions[] = {
	ZEND_FE(type_cache_stats, arginfo_type_cache_stats)
	ZEND_FE(type_cache_clear, arginfo_type_cache_clear)
	ZEND_FE_END
};

static const zend_function_entry class_Type_methods[] = {
	ZEND_ME(Type, __construct, arginfo_class_Type___construct, ZEND_ACC_PUBLIC)
	ZEND_FE_END
};

static const zend_function_entry class_TypeReturn_methods[] = {
	ZEND_ME(TypeReturn, __construct, arginfo_class_TypeReturn___construct, ZEND_ACC_PUBLIC)
	ZEND_FE_END
};

static zend_class_entry *register_class_Type(void)
{
	zend_class_entry ce, *class_entry;

	INIT_CLASS_ENTRY(ce, "Type", class_Type_methods);
#if PHP_VERSION_ID >= 80400
	class_entry = zend_register_internal_class_with_flags(&ce, NULL, 0);
#else
	class_entry = zend_register_internal_class_ex(&ce, NULL);
#endif

	return class_entry;
}

static zend_class_entry *register_class_TypeReturn(void)
{
	zend_class_entry ce, *class_entry;

	INIT_CLASS_ENTRY(ce, "TypeReturn", class_TypeReturn_methods);
#if PHP_VERSION_ID >= 80400
	class_entry = zend_register_internal_class_with_flags(&ce, NULL, 0);
#else
	class_entry = zend_register_internal_class_ex(&ce, NULL);
#endif

	return class_entry;
}
