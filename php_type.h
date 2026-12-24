#ifndef PHP_TYPE_EXT_H
#define PHP_TYPE_EXT_H

#include "php.h"

extern zend_module_entry type_module_entry;
#define phpext_type_ptr &type_module_entry

#define PHP_TYPE_VERSION "0.1.0"

#if defined(ZTS) && defined(COMPILE_DL_TYPE)
ZEND_TSRMLS_CACHE_EXTERN()
#endif

#endif
