<?php

// Usage: php -d extension=modules/type.so test.php

class Test {
    #[Type('int[] | string[]')]
    public array $foo;

    #[Type('float[]')]
    public array $baz;

    #[Type(foo: 'int[] | string[]', baz: 'float[]')]
    #[TypeReturn('string[]')]
    public function testArray(array $foo, string $bar, array $baz): array {
        return [];
    }
}


#[Type(foo: 'int[] | string[]', baz: 'float[]')]
#[TypeReturn('string[] | Test[]')]
function testArray(array $foo, string $bar, array $baz): array {
    //var_dump($foo);
    return ['asd'];
}


$foo = [1, 2];
$baz = [1.12];
for ($i = 0; $i < 1000; $i++) {
    testArray($foo, '', $baz);
}
$foo = [1, 2, 3];
$baz = [1.12];
for ($i = 0; $i < 1000; $i++) {
    testArray($foo, '', $baz);
}

$ref = 42;
$test = new Test();
$test->foo = [1,1,2, 1, $ref];
sort($test->foo);
$test->baz = [1.1];
var_dump($test);
