# Análise de cobertura e lacunas

Este documento responde ao item de cobertura da entrega: apresenta os números
medidos, separa o código autoral da biblioteca e da planta fornecida, e justifica
cada caminho que ficou sem teste. A matriz da seção 6.1 do
[README](../README.md#61-matriz-de-testes-da-entrega) associa os mesmos objetos aos
testes que os exercitam.

## 1. Como os números foram obtidos

A medição usa os mesmos testes da entrega, com instrumentação, pelo alvo do
Makefile:

```bash
make cobertura ETAPA=03 PYTHON=.venv/bin/python
```

O alvo `tools/cobertura.py` recompila o C++ com `--coverage`, executa
`coverage run tools/testar.py` e grava, mesmo quando algum teste falha:

- `build/relatorios/cpp/index.html` — linhas, ramos e funções do C++;
- `build/relatorios/python/index.html` — o mesmo para Python;
- `build/relatorios/cpp/resumo.json` e `build/relatorios/python/resumo.json` —
  os dados usados nas tabelas abaixo.

Os números desta análise foram medidos em 08/12/2026, sobre a árvore que deu
origem ao commit `b9b63f0`, e conferidos nos dois `resumo.json` e nos HTMLs
gerados.

### Ressalva sobre a execução local

Neste ambiente local (WSL, Python 3.14), três testes fornecidos excederam o
timeout durante a instrumentação:

- `test_cli_gera_snapshot` (limite de 10 s no `subprocess`);
- `test_comissionamento_manual` (limite de 10 s);
- `test_apresenta_leitura_do_controlador` (limite de 20 s no `AppTest`).

Por isso `make cobertura` terminou com código 1. Isso não é falha dos testes
autorais e não interrompe a geração dos relatórios: `tools/cobertura.py` mede,
grava e só então devolve o código de saída. A consequência é que os percentuais
abaixo são um **limite inferior**: algum caminho que esses três testes
exercitariam depois do ponto de timeout pode ter ficado de fora. Os testes
autorais não estão entre os que estouraram o tempo.

A CI do mesmo commit passou nas execuções
[48070682249](https://github.com/tainajesus2016-lgtm/poo-planta-controle/actions/runs/48070682249)
e
[48070666579](https://github.com/tainajesus2016-lgtm/poo-planta-controle/actions/runs/48070666579)
e publicou o artefato `cobertura` (id `16171744382`). O download do artefato
exige autenticação no GitHub; a API respondeu `401` sem token, por isso as
tabelas usam a medição local, não uma cópia do artefato da CI.

### Como ler as métricas

- **Linhas** indicam que a instrução foi executada, não que o resultado estava
  correto. A verificação de resultado está na matriz de testes e nos `asserts`.
- **Ramos** contam cada decisão booleana. Expressões com `&&`/`||` geram vários
  ramos na mesma linha; por isso o percentual de ramos é naturalmente menor.
- Os cabeçalhos `portas.hpp`, `estrategia.hpp`, `gerenciador_comandos.hpp` e
  `regras_alarme.hpp` aparecem com 50% de linhas porque o destrutor virtual
  declarado no cabeçalho não é executado por nenhum teste. Não é caminho de
  negócio.
- `include/nlohmann/json.hpp` é biblioteca de terceiros. Ela fica em tabela
  separada para não diluir o percentual do código do trabalho.
- `planta/simulador.py` é código fornecido, não autoral. Ele aparece na tabela
  Python apenas para que o total do relatório seja reproduzível.

## 2. Visão geral

| Conjunto | Linhas | Ramos | Funções |
|---|---:|---:|---:|
| C++ — total do relatório | 2.464 / 4.472 (**55,1%**) | 1.368 / 4.488 (**30,5%**) | 435 / 602 (**72,3%**) |
| C++ — sem `nlohmann/json.hpp` | 663 / 783 (**84,7%**) | 736 / 1.581 (**46,6%**) | 84 / 87 (**96,6%**) |
| C++ — somente `nlohmann/json.hpp` | 1.801 / 3.689 (48,8%) | 632 / 2.907 (21,7%) | 351 / 515 (68,2%) |
| Python — total do relatório | 411 / 507 (**81,1%**) | 129 / 180 (**71,7%**) | — |
| Python — somente supervisor autoral | 304 / 396 (76,8%) | 102 / 150 (68,0%) | — |

O total C++ de 55,1% não representa a cobertura do trabalho: 3.689 das 4.472
linhas são da biblioteca JSON. Sem ela, o código C++ do projeto está em 84,7%
de linhas e 96,6% de funções. O ponto fraco real é o Python de interface:
`supervisor/app.py` tem 42% e puxa o total do supervisor para baixo.

## 3. Cobertura C++ por arquivo

| Arquivo | Linhas | Ramos | Funções |
|---|---:|---:|---:|
| `controlador/arquivos.cpp` | 18 / 18 (100%) | 8 / 16 (50,0%) | 6 / 6 (100%) |
| `controlador/controlador.cpp` | 40 / 58 (69,0%) | 39 / 98 (39,8%) | 5 / 5 (100%) |
| `controlador/estrategia.cpp` | 53 / 54 (98,1%) | 46 / 62 (74,2%) | 10 / 10 (100%) |
| `controlador/estrategia.hpp` | 1 / 2 (50,0%) | — | 1 / 1 (100%) |
| `controlador/fabrica.cpp` | 14 / 15 (93,3%) | 29 / 70 (41,4%) | 2 / 2 (100%) |
| `controlador/gerenciador_comandos.hpp` | 1 / 2 (50,0%) | — | 1 / 1 (100%) |
| `controlador/gerenciador_comandos_padrao.cpp` | 48 / 51 (94,1%) | 32 / 48 (66,7%) | 3 / 3 (100%) |
| `controlador/json_util.cpp` | 42 / 58 (72,4%) | 34 / 104 (32,7%) | 8 / 8 (100%) |
| `controlador/leitores_arquivo.cpp` | 64 / 65 (98,5%) | 97 / 174 (55,7%) | 4 / 4 (100%) |
| `controlador/main.cpp` | 21 / 68 (30,9%) | 20 / 165 (12,1%) | 1 / 3 (33,3%) |
| `controlador/portas.hpp` | 6 / 12 (50,0%) | — | 6 / 6 (100%) |
| `controlador/publicadores_arquivo.cpp` | 56 / 56 (100%) | 70 / 130 (53,8%) | 4 / 4 (100%) |
| `controlador/registro_estrategias.cpp` | 17 / 20 (85,0%) | 12 / 26 (46,2%) | 4 / 4 (100%) |
| `controlador/regras_alarme.cpp` | 85 / 97 (87,6%) | 110 / 240 (45,8%) | 13 / 13 (100%) |
| `controlador/regras_alarme.hpp` | 2 / 4 (50,0%) | — | 2 / 2 (100%) |
| `controlador/repositorio_estado_arquivo.cpp` | 70 / 74 (94,6%) | 78 / 152 (51,3%) | 3 / 3 (100%) |
| `controlador/tempo.cpp` | 60 / 64 (93,8%) | 58 / 104 (55,8%) | 8 / 9 (88,9%) |
| `controlador/validacao.cpp` | 65 / 65 (100%) | 103 / 192 (53,6%) | 3 / 3 (100%) |
| `controlador/include/nlohmann/json.hpp` (terceiros) | 1.801 / 3.689 (48,8%) | 632 / 2.907 (21,7%) | 351 / 515 (68,2%) |

As linhas não executadas, por arquivo, são:

- `controlador.cpp`: 80–83, 88–91, 96–99, 113–119;
- `json_util.cpp`: 20–21, 38–43, 69, 82, 88–90, 97–99;
- `main.cpp`: 15, 28, 30–50, 66–67, 71, 76–78, 80–82, 84, 86–88, 90, 92,
  94–95, 100, 104, 106–109, 117–122;
- `registro_estrategias.cpp`: 24, 34, 45;
- `regras_alarme.cpp`: 21, 58–59, 87–89, 116–118, 132, 178, 195;
- `repositorio_estado_arquivo.cpp`: 81–84;
- `estrategia.cpp`: 30;
- `tempo.cpp`: 20–21, 26, 29;
- `gerenciador_comandos_padrao.cpp`: 24, 53, 89;
- `leitores_arquivo.cpp`: 86;
- `fabrica.cpp`: 42.

## 4. Cobertura Python por arquivo

| Arquivo | Instruções | Ramos | Total |
|---|---:|---:|---:|
| `planta/simulador.py` (fornecido) | 107 / 111 (96%) | 27 / 30 (90%) | 95% |
| `supervisor/app.py` | 64 / 136 (47%) | 10 / 40 (25%) | **42%** |
| `supervisor/historico.py` | 78 / 83 (94%) | 21 / 26 (81%) | 91% |
| `supervisor/operacao.py` | 49 / 53 (92%) | 13 / 14 (93%) | 93% |
| `supervisor/telemetria.py` | 113 / 124 (91%) | 58 / 70 (83%) | 88% |
| **Total** | **411 / 507 (81%)** | **129 / 180 (72%)** | **79%** |

Linhas não executadas no supervisor:

- `app.py`: 16, 50, 52, 57–76, 80–82, 86–138, 175–178, 200, 206, 217–252;
- `historico.py`: 71, 87, 91, 94, 132;
- `operacao.py`: 77–78, 82–83;
- `telemetria.py`: 44–45, 61, 108, 157, 169, 183, 210, 212, 222, 230.

## 5. Lacunas e justificativas

A tabela abaixo é a parte central do item: cada lacuna tem o motivo de não estar
automatizada e o caminho para investigá-la. Nenhuma delas é funcionalidade
ausente: são caminhos implementados que a suíte ainda não visita. “Fechamento”
indica linha de `}` ou `return` que o gcov atribui como não executada mesmo com a
função chamada; não é comportamento ausente.

| Arquivo:linhas | Caminho não exercitado | Por que está descoberto | Risco e como investigar |
|---|---|---|---|
| `controlador.cpp:80–83, 88–91, 96–99` | `catch` de falha ao salvar estado, publicar comando e publicar telemetria; retorno 4 | Os testes usam pastas temporárias graváveis. Disco cheio, permissão negada e destino inválido não são simulados. | Médio: é o contrato de erro do programa. Investigar com adaptadores em memória que lançam `std::runtime_error` nos testes de arquitetura; em integração, usar pasta somente leitura e conferir o código 4 e a mensagem em `stderr`. |
| `controlador.cpp:113–119` | `catch` e espera do modo contínuo | Toda a suíte chama o binário com `--uma-vez`; o modo contínuo é um laço infinito e travaria o runner. | Médio: uma falha transitória não pode encerrar o processo. Investigar executando o binário com `timeout` curto e inspecionando o log, ou isolando o corpo do ciclo numa função testável (sem alterar o comportamento). |
| `main.cpp:15–50, 66–122` | Texto de ajuda, leitura de cada opção, opções incompletas, número inválido e erro interno (código 5) | Os testes fornecidos chamam apenas `--dados ... --uma-vez`. A CLI é fina e repete decisões já testadas nas classes. | Baixo para o controle, médio para usabilidade. Investigar com `subprocess.run` e argumentos inválidos, conferindo código 2, código 5 e `stderr`. |
| `app.py:57–76, 86–138, 217–252` | Renderização de alarmes, painel manual (`mostrar_atuacao`), gráfico de histórico e botão CSV | Exigem Streamlit em execução, estado de sessão, arquivos e cliques. O `AppTest` fornecido cobre apenas a montagem inicial do painel. | **Alto**: é a maior lacuna (42%) e a principal superfície de uso. Investigar com `streamlit.testing.v1.AppTest`, telemetria temporária, interação com `selectbox`/`button` e conferência do `operador_comando.json` publicado. |
| `app.py:175–178, 200, 206` | Queda do SQLite, aviso de histórico indisponível e aviso de telemetria antiga | Só ocorrem com banco corrompido/bloqueado ou timestamp velho; os testes usam banco novo. | Médio: o painel deve degradar sem quebrar. Investigar apontando `POO_DADOS` para um SQLite inválido e para telemetria com timestamp antigo. |
| `app.py:16, 50, 52, 80–82` | Inclusão do caminho ao rodar como script, idade negativa (futuro) e conversão de atuador | São detalhes de boot e formatação; o teste importa o módulo e usa idade positiva. | Baixo: investigar com `AppTest.from_file` e uma telemetria com timestamp futuro. |
| `regras_alarme.cpp:58–59, 87–89, 116–118, 132` | `NIVEL_ALTO`, `TEMPERATURA_ALTA`, `LEITURA_AUSENTE` e motivo `comando_invalido`/`comando_expirado` | A suíte autoral cobre a estrutura do avaliador e alguns alarmes, mas não um caso por código do contrato. | **Alto**: alarme ausente é erro silencioso. Investigar com um teste de tabela, uma aquisição por código, chamando `AvaliadorSequencial::avaliar` e comparando a lista completa. |
| `regras_alarme.cpp:21` | Retorno `nullptr` de `buscar_leitura` quando a tag não existe | A aquisição usada nos testes sempre contém `LT-01`/`TT-01`; a ausência é coberta por `LEITURA_AUSENTE`, mas não a busca em si. | Baixo: exercitar `RegraNivelBaixo` com aquisição vazia. |
| `json_util.cpp:20–21` | Campo obrigatório ausente em `campo_json` | Os testes chamam `validar_*` com documentos que falham antes, em outras validações. | Médio: investigar removendo um campo obrigatório por vez e verificando a mensagem. |
| `json_util.cpp:38–43` | Inteiro assinado fora da faixa de `int` | O caso de `unsigned` grande é testado; o de `long long` negativo/positivo fora de `int` não. | Baixo: teste de fronteira com `INT_MIN - 1` e `INT_MAX + 1`. |
| `json_util.cpp:82, 88–90, 97–99` | Falha ao abrir o `.tmp`, falha no `flush` e falha no `rename` | Exigem filesystem em falha; os testes gravam em pasta temporária normal. | Médio: a gravação atômica é a garantia contra arquivo pela metade. Investigar com pasta somente leitura, destino ocupado por diretório e um `ofstream` instrumentado. |
| `json_util.cpp:69` | `juntar_caminho` com pasta vazia | Todos os testes passam uma pasta temporária não vazia. | Baixo: chamada direta com `""`. |
| `repositorio_estado_arquivo.cpp:81–84` | Estado sem `id_pendente` mas com `atuadores_pendentes` ou `ciclo_emissao` diferente de zero | O gerenciador nunca produz essa combinação; seria preciso corromper o JSON manualmente. | Médio: é validação defensiva. Investigar com um `controlador_estado.json` inconsistente e conferir o estado vazio. |
| `tempo.cpp:20–21, 26, 29` | Ano bissexto, 29 de fevereiro e meses de 30 dias | As datas dos testes não exercitam o calendário completo. | Baixo: teste de tabela com `2024-02-29`, `2025-02-29` (inválido), `2026-04-31` (inválido) e `2026-12-31`. |
| `registro_estrategias.cpp:24, 34` | Nome vazio/fábrica nula e estratégia desconhecida | O teste registra e cria estratégias válidas; a recusa de nome vazio e de nome inexistente não tem caso. | Médio: uma estratégia desconhecida impede o programa de iniciar; investigar com `criar_estrategia("inexistente")` e `registrar_estrategia("", {})`. |
| `gerenciador_comandos_padrao.cpp:53` | Avanço de `ultimo_comando` da planta sem comando pendente | Os casos exercitam id novo, repetição e expiração, mas não a planta avançar sozinha. | Baixo/médio: investigar com estado confirmado menor que `aquisicao.ultimo_comando`. |
| `estrategia.cpp:30` | Leitura `operando` com valor nulo | O contrato usa `null` apenas com status de falha; a combinação incoerente não é testada. | Baixo: teste de robustez com `status="operando"` e `valor=nullopt`. |
| `leitores_arquivo.cpp:86` | Arquivo do operador existe mas não abre | Exige permissão negada ou arquivo bloqueado no sistema. | Baixo: investigar com permissão removida em ambiente controlado. |
| `historico.py:71, 87, 91, 94, 132` | Timestamp não textual, `leituras` não-lista, leitura não-dicionário, tag vazia e limite inválido | Os testes usam telemetria bem formada e limite padrão. | Médio: são defesas contra JSON externo. Investigar com `subTest` para cada documento malformado e conferir que nada é persistido. |
| `operacao.py:77–78, 82–83` | Erro de `OSError`/`UnicodeError` ao ler e documento recusado na leitura | Os testes cobrem ausência, JSON inválido e validação direta, mas não a leitura com erro de sistema nem a conversão da recusa em mensagem. | Médio: a tela não pode quebrar com arquivo do operador inválido. Investigar com um arquivo sem permissão e um `operador_comando.json` fora do contrato. |
| `telemetria.py:44–45, 61, 108, 157, 169, 183, 210, 212, 222, 230` | Erro de leitura do arquivo, raiz/lista/valores em formato inesperado, `agora` não-`datetime`/sem fuso e alarme não-dicionário | Os testes cobrem ausência, JSON inválido e formas comuns; os caminhos de robustez extrema não. | Baixo: são entradas hostis. Investigar com documentos com `leituras="x"`, `valores=[]`, `agora="hoje"` e `alarmes=[1]`. |
| `simulador.py:48, 134, 145–146` | Dois ramos da planta fornecida | Não é código autoral; o relatório inclui para reproduzir o total. | Não se aplica à entrega. |
| `portas.hpp`, `estrategia.hpp`, `gerenciador_comandos.hpp`, `regras_alarme.hpp` (50%) | Destrutores virtuais declarados em cabeçalho | São `= default`; não há corpo de negócio para executar. | Não é lacuna. |
| `regras_alarme.cpp` 178/195, `fabrica.cpp` 42, `gerenciador_comandos_padrao.cpp` 24/89, `registro_estrategias.cpp` 45 | Fechamentos/retornos contabilizados pelo gcov | O gcov atribui a linha de fechamento como não executada em algumas funções; as funções são chamadas e os retornos são verificados pelos testes. | Não é lacuna funcional; a inspeção do HTML confirma que as linhas anteriores executam. |

### Prioridade para fechar as lacunas

1. `app.py` (painel manual, histórico e CSV) — maior percentual descoberto e
   maior risco de regressão visível ao usuário.
2. Regras de alarme por código — um alarme que não dispara não aparece em lugar
   nenhum.
3. `controlador.cpp` — códigos 4 e modo contínuo, com adaptadores que falham em
   memória.
4. `json_util.cpp` — gravação atômica e validação de inteiros.
5. CLI (`main.cpp`) e defesas de entrada (`historico.py`, `operacao.py`,
   `telemetria.py`).

## 6. O que a cobertura não prova

Cobertura mede execução, não correção. Um caminho pode executar e produzir
resultado errado; por isso a entrega combina:

- a matriz de testes da seção 6.1 do README, com comportamento esperado e caso
  de fronteira/falha;
- os testes autorais, que verificam valores e arquivos gerados;
- a inspeção do diff e a defesa oral;
- a CI, que repete `make test` e `make cobertura` no mesmo commit.

O número de 79% do Python e de 84,7% do C++ sem a biblioteca não é uma promessa
de qualidade; é o mapa dos caminhos que a equipe já visitou. As lacunas acima
mostram exatamente onde a visita ainda falta e como fazê-la.
