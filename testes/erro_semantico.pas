program ErroSemantico;
var
  x, contador: integer;
  media: real;
  ok: boolean;
  x: real;

function dobro(n: integer): integer;
var
  local: integer;
begin
  local := n * 2;
  dobro := local
end;

function ehPositivo(n: integer): boolean;
begin
  ehPositivo := n + 1
end;

begin
  y := 5;
  contador := 7.5;
  media := contador;
  ok := contador + 1;
  if contador then
    writeln('nunca');
  contador := dobro(1, 2);
  contador := dobro(true);
  contador := triplo(3);
  writeln(local)
end.
