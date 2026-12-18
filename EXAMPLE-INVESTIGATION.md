# Example investigation

## Revalidation after comment fix

After the parser was changed to skip comments whenever it advances its lookahead token, the project built without warnings using `gcc -Wall -Wextra`. Four of the 14 original inputs exited successfully: `exemplo_pdf.pas`, `teste_comentarios_var.pas`, `teste_simples.pas`, and `teste.pas`. Nine inputs still stop at an undeclared `x`; `teste_completo.pas` stops at the negative exponent `100d-1`.

For each of the five comment examples, temporary copies with any missing declarations added were run both with and without comments. All five versions exited successfully and the output matched their comment-free equivalents. A program with comments at its beginning and end succeeded; an unclosed comment produced a lexical error. These checks do not verify the emitted instructions in a virtual machine.

## Earlier investigation before the fix
These observations were made on Windows using MSYS2 GCC 16.2.0 and the replacement hash function described in the README. The compiler stops at the first reported error, so a later issue can be masked. Exit status alone does not establish correctness.

## Original inputs

| Files | Observed result | Investigation |
| --- | --- | --- |
| `exemplo_pdf.pas`, `teste_simples.pas`, `teste.pas` | Exit 0 | Completed; generated instructions were not executed in a virtual machine. |
| `teste_comentarios_expr.pas`, `teste_comentarios_if.pas`, `teste_comentarios_io.pas`, `teste_comentarios_statements.pas`, `teste_erro.pas`, `teste_expoente_positivo.pas`, `teste_negativo.pas`, `teste_parenteses.pas`, `teste_simples_final.pas` | Exit 1; `x` undeclared | These programs use identifiers without a `var` declaration. This error hides later behavior. |
| `teste_comentarios_var.pas` | Exit 1; `y` undeclared | `y` appears after a comment in a declaration. Removing that comment in a temporary copy makes the example complete. The parser inserts the token after the comma before skipping the comment. |
| `teste_completo.pas` | Exit 1; lexical error at `100d-1` | The integer lexer explicitly rejects negative exponents. Replacing that literal with `100` in a temporary copy makes the example complete. |

## Follow-up experiments

Temporary copies of the nine programs with undeclared identifiers were given the declaration `var x, y, z, a, b: integer;` after the program header. The originals were not changed.

- The comment examples for `if` and between statements, positive exponents, parentheses, and simple assignment then exited successfully.
- `teste_erro.pas` then reported the missing closing parenthesis at the semicolon, as its input suggests.
- `teste_negativo.pas` then reported a lexical error for its negative exponent, consistent with the implemented rule.
- `teste_comentarios_expr.pas` then reported a syntax error at `+` after a comment in an expression.
- `teste_comentarios_io.pas` then reported an undeclared empty identifier after a comment between input parameters.

The comment cases indicated limitations in comment handling at particular token boundaries; those cases were addressed and revalidated as described above. No claim is made here about whether negative exponents should be accepted by the original course specification, which was not supplied. Tests checked exit status and reported output, not correctness of all emitted instructions.
