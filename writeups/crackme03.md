# Crackme 03 — XOR variável por posição

**Técnica:** leitura da lógica + inversão de transformação dependente do índice
**Dificuldade:** intermediário

## Alvo
Mesma interface, senha novamente ausente do texto do binário.

## Abordagem
Como no crackme 02, a busca de strings não revela a senha e é preciso ler a
validação. A diferença é que agora a transformação **muda a cada posição**:

1. Chave fixa: `6A 0B 75 73 6A 0C 12 74`.
2. Laço: `if ((buf[i] ^ (0x3A + i)) != chave[i]) falhou`.

O XOR não é mais uma constante: é `0x3A + i`, ou seja, varia com o índice. Isso
quebra a tentativa ingênua de aplicar uma única constante a todos os bytes.

Invertendo posição a posição: `buf[i] = chave[i] ^ (0x3A + i)`.

Aplicando a cada índice de 0 a 7: `P0INT3R5`.

## Resultado
Senha: `P0INT3R5` → "Acesso liberado!" (exit code 0).

## Lição
Transformações dependentes do índice (posição, contador, estado anterior) são o
degrau seguinte da ofuscação. A estratégia não muda — ler a lógica e inverter —
mas é preciso respeitar a variação por byte em vez de assumir uma chave única.
