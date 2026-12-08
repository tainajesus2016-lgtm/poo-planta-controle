# Registro de uso de IA da equipe

O código inicial fornecido pelo docente é identificado pelo primeiro commit.
Registre abaixo o uso de IA nas alterações da equipe; se não houve, registre isso.

| Data e ferramenta | Pedido | Aceito | Rejeitado | Justificativa técnica e validação |
|---|---|---|---|---|
| 2026-11-16 · OpenCode/DeepSeek V4.1 Flash | Reorganizar o controlador em portas e adaptadores (SOLID), preservando o contrato e a API usada pelos testes | Separação de `Arquivos` em adaptadores, injeção de `Dependencias`, fábrica, registro de estratégias, catálogo de regras de alarme e teste de arquitetura em memória | Refatorações que quebrassem `Controlador(pasta)`, `Arquivos::*` ou `Histerese`; nenhum comportamento do contrato foi alterado | Validação: `make test ETAPA=03 PYTHON=.venv/bin/python` com os testes fornecidos, os autorais C++ (3 executáveis) e os 18 casos autorais Python aprovados |
