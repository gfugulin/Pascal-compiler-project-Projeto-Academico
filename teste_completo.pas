program exemplo;
var
    a, b, c: integer;
    ch1, ch2: char;
    flag: boolean;
begin
    (* Comentário de teste *)
    a := 10;
    b := 5d2;
    c := 100d-1;
    ch1 := 'X';
    ch2 := 'Y';
    flag := true;
    
    if a > b then
        write(a)
    else
        write(b);
    
    while c <> 0 do
    begin
        c := c - 1;
        if c = 5 then
            flag := false
    end;
    
    (* Outro comentário *)
    read(ch1, ch2)
end.
