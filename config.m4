dnl config.m4 for the type extension

PHP_ARG_ENABLE([type],
  [whether to enable the Type extension],
  [AS_HELP_STRING([--enable-type], [Enable the Type/Param/Returns attribute extension])],
  [yes])

if test "$PHP_TYPE" != "no"; then
  CFLAGS="$CFLAGS -Wall -Wextra -Wno-unused-parameter -fvisibility=hidden"

  TYPE_ARCH_FLAGS=""
  case "$host_os" in
    linux*)
      case "$host_cpu" in
        x86_64|amd64) TYPE_ARCH_FLAGS="-march=x86-64-v3 -mtune=generic" ;;
        aarch64|arm64) TYPE_ARCH_FLAGS="-march=armv8-a -mtune=generic" ;;
      esac
      ;;
    darwin*)
      case "$host_cpu" in
        x86_64|amd64) TYPE_ARCH_FLAGS="-march=x86-64-v3 -mtune=generic" ;;
        aarch64|arm64) TYPE_ARCH_FLAGS="-mcpu=apple-m1" ;;
      esac
      ;;
  esac

  PHP_NEW_EXTENSION(type, type.c type_ast.c type_parser.c type_cache.c type_validate.c type_validate_util.c type_property.c type_temp.c type_simulate.c type_op_util.c type_op_ref.c type_op_write.c type_call.c,
      $ext_shared,, -DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 $TYPE_ARCH_FLAGS -g0)
fi
