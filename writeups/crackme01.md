# Crackme 01 — Senha em texto claro

**Técnica:** busca de strings + cross-reference
**Dificuldade:** iniciante

## Alvo
Um executável de console que pede uma senha e responde "Acesso liberado!" ou "Negado.".

## Abordagem
Quando um programa compara a entrada do usuário com um valor fixo, esse valor
frequentemente vive no binário como uma string literal. O primeiro movimento é
sempre listar as strings.

1. Extração de strings do `.exe` (equivalente à ferramenta `strings`, ou
   `Search → For Strings` no Ghidra).
2. Entre as mensagens (`Digite a senha:`, `Negado.`, `Acesso liberado!`) aparece
   um candidato claro: `JOVIZEIRA2026`.
3. No Ghidra, seguir a cross-reference dessa string leva direto ao `strcmp` dentro
   de `main`, confirmando que é o valor comparado com a entrada.

## Resultado
Senha: `JOVIZEIRA2026` → "Acesso liberado!" (exit code 0).

## Lição
O padrão "achar string → seguir xref → entender a checagem" é um dos movimentos
mais frequentes em engenharia reversa. Funciona aqui porque o autor embutiu o
segredo como texto — um erro comum que vale sempre testar primeiro.
