program teste;
var
    x, y: integer;
    ch: char;
begin
    (* Este é um comentário de teste *)
    x := 10;
    y := 20d2;
    ch := 'A';
    if x < y then
        write(x)
    else
        write(y);
    while x > 0 do
        x := x - 1
end.
