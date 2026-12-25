<?php

/** @generate-class-entries */

// The extension registers these internal symbols itself. Keep the definitions
// conditional so this file can also be included by runtime scripts.
if (!extension_loaded('type')) {
    #[Attribute(Attribute::TARGET_PROPERTY | Attribute::IS_REPEATABLE)]
    class Type
    {
        public function __construct(mixed ...$types) {}
    }

    #[Attribute(Attribute::TARGET_PARAMETER | Attribute::TARGET_FUNCTION | Attribute::TARGET_METHOD | Attribute::IS_REPEATABLE)]
    class Param
    {
        public function __construct(mixed ...$types) {}
    }

    #[Attribute(Attribute::TARGET_FUNCTION | Attribute::TARGET_METHOD | Attribute::IS_REPEATABLE)]
    class Returns
    {
        public function __construct(mixed ...$types) {}
    }

    function type_cache_stats(): array {}

    function type_cache_clear(): void {}
}
