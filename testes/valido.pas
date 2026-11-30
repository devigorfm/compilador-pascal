program Media;
{ programa valido sem funcoes }
var
  nota1, nota2: integer;
  media: real;
  aprovado: boolean;
begin
  nota1 := 7;
  nota2 := 8;
  media := (nota1 + nota2) / 2;
  aprovado := media >= 6;
  if aprovado then
    writeln('Aprovado com media ', media)
  else
    writeln('Reprovado');
  while nota1 < 10 do
    nota1 := nota1 + 1
end.
