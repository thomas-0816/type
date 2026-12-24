--TEST--
Type: parentheses, whitespace, and operator precedence
--EXTENSIONS--
type
--FILE--
<?php

interface Alpha {}
interface Beta {}
interface Gamma {}

class AlphaOnly implements Alpha {}
class BetaOnly implements Beta {}
class GammaImpl implements Gamma {}
class BothAlphaBeta implements Alpha, Beta {}
class AlphaGamma implements Alpha, Gamma {}

class ParenIntProp           { #[Type('(int)')]                     public $v; }
class NestedParenProp        { #[Type('((int | string))')]         public $v; }
class WhitespaceUnionProp    { #[Type('  int  |  string  ')]       public $v; }
class WhitespaceListProp     { #[Type(' ( int | string ) [ ] ')]   public $v; }
class NullableWhitespaceProp { #[Type('? int')]                    public $v; }
class NullableParenProp      { #[Type('? ( int )')]                public $v; }
class PrecedenceListProp     { #[Type('int | string[]')]           public $v; }
class PrecedenceIntersectProp{ #[Type('Alpha & Beta | Gamma')]     public $v; }
class ParenIntersectUnionProp{ #[Type('(Alpha | Beta) & Gamma')]   public $v; }
class ParenUnionIntersectProp{ #[Type('(Alpha & Beta) | Gamma')]   public $v; }
class ParenListProp          { #[Type('(int[])')]                  public $v; }

function expect_valid(object $obj, string $label, mixed $value): void
{
    try {
        $obj->v = $value;
        echo "valid ok: $label\n";
    } catch (Throwable $e) {
        echo "UNEXPECTED ", get_class($e), ": $label (", $e->getMessage(), ")\n";
    }
}

function expect_invalid(object $obj, string $label, mixed $value): void
{
    try {
        $obj->v = $value;
        echo "UNEXPECTED ACCEPT: $label\n";
    } catch (TypeError $e) {
        echo "invalid ok: $label\n";
    } catch (Throwable $e) {
        echo "WRONG EXCEPTION ", get_class($e), ": $label (", $e->getMessage(), ")\n";
    }
}

$paren = new ParenIntProp;
expect_valid($paren, '(int) accepts int', 1);
expect_invalid($paren, '(int) rejects string', '1');

$nestedParen = new NestedParenProp;
expect_valid($nestedParen, '((int | string)) accepts int', 1);
expect_valid($nestedParen, '((int | string)) accepts string', 'x');
expect_invalid($nestedParen, '((int | string)) rejects float', 1.5);

$wsUnion = new WhitespaceUnionProp;
expect_valid($wsUnion, 'whitespace union accepts int', 1);
expect_valid($wsUnion, 'whitespace union accepts string', 'x');
expect_invalid($wsUnion, 'whitespace union rejects float', 1.5);

$wsList = new WhitespaceListProp;
expect_valid($wsList, 'whitespace parenthesized list accepts mixed scalars', [1, 'x']);
expect_valid($wsList, 'whitespace parenthesized list accepts empty', []);
expect_invalid($wsList, 'whitespace parenthesized list rejects bad element', [1, 1.5]);
expect_invalid($wsList, 'whitespace parenthesized list rejects associative', ['a' => 1]);

$nullableWs = new NullableWhitespaceProp;
expect_valid($nullableWs, '? int accepts int', 1);
expect_valid($nullableWs, '? int accepts null', null);
expect_invalid($nullableWs, '? int rejects string', 'x');

$nullableParen = new NullableParenProp;
expect_valid($nullableParen, '? ( int ) accepts int', 1);
expect_valid($nullableParen, '? ( int ) accepts null', null);
expect_invalid($nullableParen, '? ( int ) rejects string', 'x');

$precedenceList = new PrecedenceListProp;
expect_valid($precedenceList, 'int | string[] accepts int', 1);
expect_valid($precedenceList, 'int | string[] accepts string list', ['a', 'b']);
expect_invalid($precedenceList, 'int | string[] rejects int list', [1, 2]);
expect_invalid($precedenceList, 'int | string[] rejects float', 1.5);

$precedenceIntersect = new PrecedenceIntersectProp;
expect_valid($precedenceIntersect, 'Alpha & Beta | Gamma accepts BothAlphaBeta', new BothAlphaBeta);
expect_valid($precedenceIntersect, 'Alpha & Beta | Gamma accepts GammaImpl', new GammaImpl);
expect_invalid($precedenceIntersect, 'Alpha & Beta | Gamma rejects AlphaOnly', new AlphaOnly);

$parenIntersect = new ParenIntersectUnionProp;
expect_valid($parenIntersect, '(Alpha | Beta) & Gamma accepts AlphaGamma', new AlphaGamma);
expect_invalid($parenIntersect, '(Alpha | Beta) & Gamma rejects BothAlphaBeta', new BothAlphaBeta);
expect_invalid($parenIntersect, '(Alpha | Beta) & Gamma rejects GammaImpl', new GammaImpl);

$parenUnionIntersect = new ParenUnionIntersectProp;
expect_valid($parenUnionIntersect, '(Alpha & Beta) | Gamma accepts BothAlphaBeta', new BothAlphaBeta);
expect_valid($parenUnionIntersect, '(Alpha & Beta) | Gamma accepts GammaImpl', new GammaImpl);
expect_valid($parenUnionIntersect, '(Alpha & Beta) | Gamma accepts AlphaGamma', new AlphaGamma);
expect_invalid($parenUnionIntersect, '(Alpha & Beta) | Gamma rejects AlphaOnly', new AlphaOnly);
expect_invalid($parenUnionIntersect, '(Alpha & Beta) | Gamma rejects BetaOnly', new BetaOnly);
expect_invalid($parenUnionIntersect, '(Alpha & Beta) | Gamma rejects stdClass', new stdClass);

$parenList = new ParenListProp;
expect_valid($parenList, '(int[]) accepts int list', [1, 2]);
expect_invalid($parenList, '(int[]) rejects associative', ['a' => 1]);
expect_invalid($parenList, '(int[]) rejects scalar', 1);

?>
--EXPECT--
valid ok: (int) accepts int
invalid ok: (int) rejects string
valid ok: ((int | string)) accepts int
valid ok: ((int | string)) accepts string
invalid ok: ((int | string)) rejects float
valid ok: whitespace union accepts int
valid ok: whitespace union accepts string
invalid ok: whitespace union rejects float
valid ok: whitespace parenthesized list accepts mixed scalars
valid ok: whitespace parenthesized list accepts empty
invalid ok: whitespace parenthesized list rejects bad element
invalid ok: whitespace parenthesized list rejects associative
valid ok: ? int accepts int
valid ok: ? int accepts null
invalid ok: ? int rejects string
valid ok: ? ( int ) accepts int
valid ok: ? ( int ) accepts null
invalid ok: ? ( int ) rejects string
valid ok: int | string[] accepts int
valid ok: int | string[] accepts string list
invalid ok: int | string[] rejects int list
invalid ok: int | string[] rejects float
valid ok: Alpha & Beta | Gamma accepts BothAlphaBeta
valid ok: Alpha & Beta | Gamma accepts GammaImpl
invalid ok: Alpha & Beta | Gamma rejects AlphaOnly
valid ok: (Alpha | Beta) & Gamma accepts AlphaGamma
invalid ok: (Alpha | Beta) & Gamma rejects BothAlphaBeta
invalid ok: (Alpha | Beta) & Gamma rejects GammaImpl
valid ok: (Alpha & Beta) | Gamma accepts BothAlphaBeta
valid ok: (Alpha & Beta) | Gamma accepts GammaImpl
valid ok: (Alpha & Beta) | Gamma accepts AlphaGamma
invalid ok: (Alpha & Beta) | Gamma rejects AlphaOnly
invalid ok: (Alpha & Beta) | Gamma rejects BetaOnly
invalid ok: (Alpha & Beta) | Gamma rejects stdClass
valid ok: (int[]) accepts int list
invalid ok: (int[]) rejects associative
invalid ok: (int[]) rejects scalar
