# Codificação de Huffman em C

Este projeto contém um programa em C que implementa o algoritmo de **Codificação de Huffman**:

- Lê uma string de entrada (ou usa o exemplo `Eerie eyes seen near lake.`)
- Calcula frequência de caracteres
- Monta uma fila de prioridade (min-heap) manualmente
- Constrói a árvore de Huffman
- Gera os códigos binários para cada caractere
- Compacta o texto em uma sequência de bits
- (Opcional) Descompacta para validar

## Como compilar e executar (Windows / PowerShell)

```powershell
cd c:\src\estruturas-trabalho
gcc -std=c11 -Wall -Wextra -O2 main.c codigo.c -o huffman.exe
.\huffman.exe
```

Ao rodar, pressione **ENTER** para usar o exemplo.

