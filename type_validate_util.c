#include "type_internal.h"

/* Validation path rendering and per-call memoization cache. */

static void php_validate_path_append_key(
    php_validate_ctx *ctx,
    zend_ulong index,
    zend_string *key)
{
    char part[96];
    int len;

    if (key) {
        int key_len = (int)MIN(ZSTR_LEN(key), 40);
        len = snprintf(part, sizeof(part), "[\"%.*s%s\"]",
            key_len, ZSTR_VAL(key), ZSTR_LEN(key) > 40 ? "..." : "");
    } else {
        len = snprintf(part, sizeof(part), "[%ld]", (long)index);
    }

    if (len < 0) {
        return;
    }
    if ((size_t)len >= sizeof(part)) {
        len = (int)sizeof(part) - 1;
    }

    if (ctx->path_len + (uint32_t)len < sizeof(ctx->path)) {
        memcpy(ctx->path + ctx->path_len, part, (size_t)len);
        ctx->path_len += (uint32_t)len;
        ctx->path[ctx->path_len] = '\0';
    }
}

static void php_validate_path_render_parent(
    php_validate_ctx *ctx,
    const php_validate_path *path)
{
    if (!path) {
        return;
    }
    php_validate_path_render_parent(ctx, path->parent);
    php_validate_path_append_key(ctx, path->index, path->key);
}

void php_validate_path_render(
    php_validate_ctx *ctx,
    const php_validate_path *path)
{
    ctx->path[0] = '\0';
    ctx->path_len = 0;
    php_validate_path_render_parent(ctx, path);
}

void php_validate_path_render_extra(
    php_validate_ctx *ctx,
    const php_validate_path *path,
    zend_ulong index,
    zend_string *key)
{
    php_validate_path_render(ctx, path);
    php_validate_path_append_key(ctx, index, key);
}

bool php_validate_cache_contains(
    const php_validate_cache *cache,
    const HashTable *ht,
    const php_type_node *node)
{
    for (uint32_t i = 0; i < cache->count; i++) {
        if (cache->entries[i].ht == ht && cache->entries[i].node == node) {
            return true;
        }
    }
    return false;
}

void php_validate_cache_insert(
    php_validate_cache *cache,
    const HashTable *ht,
    const php_type_node *node)
{
    if (cache->count >= PHP_VALIDATE_CACHE_SIZE) {
        return;
    }
    cache->entries[cache->count].ht = ht;
    cache->entries[cache->count].node = node;
    cache->count++;
}
