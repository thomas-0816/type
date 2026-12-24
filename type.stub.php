<?php

/** @generate-class-entries */

#[Attribute()]
class Type
{
    public function __construct(mixed ...$types) {}
}


#[Attribute()]
class TypeReturn
{
    public function __construct(mixed ...$types) {}
}

function type_cache_stats(): array {}

function type_cache_clear(): void {}
