--TEST--
Type: class and interface names, inheritance, self, static, parent
--EXTENSIONS--
type
--FILE--
<?php

namespace App {
    use Type;

    class Foo {}
    class SubFoo extends Foo {}
    interface Bar {}
    class BarImpl implements Bar {}

    class RelativeFooProp {
        #[Type('Foo')]
        public $v;
    }

    class FqFooProp {
        #[Type('\App\Foo')]
        public $v;
    }

    class FqBarProp {
        #[Type('\App\Bar')]
        public $v;
    }
}

namespace {
    class Foo {}
    class OtherClass {}

    class B {}
    class A extends B {}
    class AChild extends A {}
    class BChild extends B {}

    class C {
        #[Type('A')]
        public $a;

        #[Type('B')]
        public $b;
    }

    class BasicFooProp {
        #[Type('Foo')]
        public $v;
    }

    class AppFooProp {
        #[Type('\App\Foo')]
        public $v;
    }

    class AppBarProp {
        #[Type('\App\Bar')]
        public $v;
    }

    class SelfProp {
        #[Type('self')]
        public $v;
    }

    class SelfChild extends SelfProp {}

    class StaticProp {
        #[Type('static')]
        public $v;
    }

    class StaticChild extends StaticProp {}

    class ParentBase {}

    class ParentProp extends ParentBase {
        #[Type('parent')]
        public $v;
    }

    class ParentSibling extends ParentBase {}

    function expect_valid(object $obj, string $label, mixed $value, string $property = 'v'): void
    {
        try {
            $obj->$property = $value;
            echo "valid ok: $label\n";
        } catch (Throwable $e) {
            echo "UNEXPECTED ", get_class($e), ": $label (", $e->getMessage(), ")\n";
        }
    }

    function expect_invalid(object $obj, string $label, mixed $value, string $property = 'v'): void
    {
        try {
            $obj->$property = $value;
            echo "UNEXPECTED ACCEPT: $label\n";
        } catch (TypeError $e) {
            echo "invalid ok: $label\n";
        } catch (Throwable $e) {
            echo "WRONG EXCEPTION ", get_class($e), ": $label (", $e->getMessage(), ")\n";
        }
    }

    $globalFoo = new Foo;
    $appFoo = new \App\Foo;
    $appSubFoo = new \App\SubFoo;
    $appBarImpl = new \App\BarImpl;
    $std = new stdClass;

    $basicFoo = new BasicFooProp;
    expect_valid($basicFoo, 'Foo matches global Foo', $globalFoo);
    expect_invalid($basicFoo, 'Foo rejects App\\Foo', $appFoo);
    expect_invalid($basicFoo, 'Foo rejects stdClass', $std);

    $appFooProp = new AppFooProp;
    expect_valid($appFooProp, '\App\Foo matches App\Foo', $appFoo);
    expect_valid($appFooProp, '\App\Foo matches App\SubFoo', $appSubFoo);
    expect_invalid($appFooProp, '\App\Foo rejects global Foo', $globalFoo);
    expect_invalid($appFooProp, '\App\Foo rejects stdClass', $std);

    $appBarProp = new AppBarProp;
    expect_valid($appBarProp, '\App\Bar matches implementation', $appBarImpl);
    expect_invalid($appBarProp, '\App\Bar rejects App\Foo', $appFoo);
    expect_invalid($appBarProp, '\App\Bar rejects stdClass', $std);

    $relativeFoo = new \App\RelativeFooProp;
    expect_valid($relativeFoo, 'namespace-relative Foo matches App\Foo', $appFoo);
    expect_invalid($relativeFoo, 'namespace-relative Foo rejects global Foo', $globalFoo);

    $fqFoo = new \App\FqFooProp;
    expect_valid($fqFoo, 'App\FqFooProp matches App\Foo', $appFoo);
    expect_invalid($fqFoo, 'App\FqFooProp rejects global Foo', $globalFoo);

    $fqBar = new \App\FqBarProp;
    expect_valid($fqBar, 'App\FqBarProp matches App\Bar implementation', $appBarImpl);
    expect_invalid($fqBar, 'App\FqBarProp rejects App\Foo', $appFoo);

    $c = new C;
    expect_valid($c, 'A property accepts A instance', new A, 'a');
    expect_valid($c, 'A property accepts A subclass', new AChild, 'a');
    expect_invalid($c, 'A property rejects B base', new B, 'a');
    expect_invalid($c, 'A property rejects BChild sibling', new BChild, 'a');
    expect_invalid($c, 'A property rejects stdClass', $std, 'a');
    expect_valid($c, 'B property accepts B instance', new B, 'b');
    expect_valid($c, 'B property accepts A subclass', new A, 'b');
    expect_valid($c, 'B property accepts transitive A subclass', new AChild, 'b');
    expect_valid($c, 'B property accepts BChild subclass', new BChild, 'b');
    expect_invalid($c, 'B property rejects stdClass', $std, 'b');

    $self = new SelfProp;
    expect_valid($self, 'self matches declaring class', new SelfProp);
    expect_valid($self, 'self matches subclass', new SelfChild);
    expect_invalid($self, 'self rejects stdClass', $std);
    expect_invalid($self, 'self rejects unrelated class', new OtherClass);

    $static = new StaticProp;
    expect_valid($static, 'static matches declaring class', new StaticProp);
    expect_valid($static, 'static matches subclass', new StaticChild);
    expect_invalid($static, 'static rejects stdClass', $std);
    expect_invalid($static, 'static rejects unrelated class', new OtherClass);

    $parent = new ParentProp;
    expect_valid($parent, 'parent matches base class', new ParentBase);
    expect_valid($parent, 'parent matches sibling subclass', new ParentSibling);
    expect_valid($parent, 'parent matches child instance', new ParentProp);
    expect_invalid($parent, 'parent rejects stdClass', $std);
    expect_invalid($parent, 'parent rejects unrelated class', new Foo);
}

?>
--EXPECT--
valid ok: Foo matches global Foo
invalid ok: Foo rejects App\Foo
invalid ok: Foo rejects stdClass
valid ok: \App\Foo matches App\Foo
valid ok: \App\Foo matches App\SubFoo
invalid ok: \App\Foo rejects global Foo
invalid ok: \App\Foo rejects stdClass
valid ok: \App\Bar matches implementation
invalid ok: \App\Bar rejects App\Foo
invalid ok: \App\Bar rejects stdClass
valid ok: namespace-relative Foo matches App\Foo
invalid ok: namespace-relative Foo rejects global Foo
valid ok: App\FqFooProp matches App\Foo
invalid ok: App\FqFooProp rejects global Foo
valid ok: App\FqBarProp matches App\Bar implementation
invalid ok: App\FqBarProp rejects App\Foo
valid ok: A property accepts A instance
valid ok: A property accepts A subclass
invalid ok: A property rejects B base
invalid ok: A property rejects BChild sibling
invalid ok: A property rejects stdClass
valid ok: B property accepts B instance
valid ok: B property accepts A subclass
valid ok: B property accepts transitive A subclass
valid ok: B property accepts BChild subclass
invalid ok: B property rejects stdClass
valid ok: self matches declaring class
valid ok: self matches subclass
invalid ok: self rejects stdClass
invalid ok: self rejects unrelated class
valid ok: static matches declaring class
valid ok: static matches subclass
invalid ok: static rejects stdClass
invalid ok: static rejects unrelated class
valid ok: parent matches base class
valid ok: parent matches sibling subclass
valid ok: parent matches child instance
invalid ok: parent rejects stdClass
invalid ok: parent rejects unrelated class
