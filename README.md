# Planta, controlador e supervisório — starter de POO

Repositório-base público: `rafaelrezo/poo-planta-controle`.
Faça fork para desenvolver seu projeto. A planta de tanque é fornecida pronta;
o controlador C++ e o Streamlit são esqueletos executáveis com comportamento
incompleto identificado. A planta também pode ser usada isoladamente em aulas
de arquivos, JSON, validação e tratamento de erros.

Você começará executando a planta pronta, verá o arquivo criado e só depois
desenvolverá os outros programas. Execute os comandos no terminal, na pasta
que contém este README e o `Makefile`. Não é necessário usar Streamlit para
começar a gerar ou ler os dados.

```text
Planta pronta -> planta.json -> seu controlador C++ -> telemetria.json -> sua tela
     ^                                  |
     +---------- comando_planta.json ----+
```

## 1. O que já funciona

| Parte | Estado inicial | Responsabilidade |
|---|---|---|
| `planta/simulador.py` | pronta, testada, biblioteca padrão Python | gerar leituras e aplicar comandos |
| `controlador/main.cpp` | compila e informa que está incompleto | aquisição e controle a desenvolver |
| `supervisor/app.py` | abre uma página inicial | supervisão a desenvolver |
| `tools/enviar_comando.py` | pronto | teste manual de atuação, sem política automática |
| `docs/CONTRATO.md` | fornecido | formato, autoria dos arquivos e regras de troca |

Não há algoritmo automático de controle fornecido. Tanque, nível e temperatura
são um ponto de partida; outro contexto pode ser escolhido e documentado.
O enunciado e os critérios de avaliação são distribuídos separadamente pelo docente.

## 2. Fork e requisitos

Use Python 3.12+, compilador C++17 e GNU Make (Linux, WSL ou ambiente equivalente).
No WSL, execute os comandos a partir da raiz do projeto e use `PYTHON=python3`
quando precisar escolher o interpretador; o `python3.15` existe apenas no
ambiente Windows. Primeiro faça fork pela interface do GitHub. Substitua
`SEU_USUARIO` abaixo:

```bash
git clone https://github.com/SEU_USUARIO/poo-planta-controle.git
cd poo-planta-controle
git remote -v
git switch -c projeto/00-ambiente
make test ETAPA=00
```

Mantenha somente `origin`, apontando para seu fork. Abra todas as PRs da branch
para a `main` do próprio fork. Não adicione `upstream` nem abra PR contra a base
do professor. Preserve os commits iniciais e acrescente o trabalho da equipe.

O comando compila o C++ com avisos tratados como erros e roda os testes da planta.
Resultado esperado: `OK`. A etapa 00 confirma a infraestrutura, não o projeto pronto.
Se aparecer `command not found`, confira se Python, g++ e Make estão instalados
no terminal Linux/WSL que você está usando. `git remote -v` deve mostrar somente
`origin`, com o endereço do seu fork nas linhas de leitura e escrita.

## 3. Experimentar arquivos antes de implementar o controle

### 3.1. Gerar uma primeira aquisição

Na raiz do fork, execute este comando. Ele cria a pasta `dados` automaticamente,
simula três ciclos e encerra; você não precisa interrompê-lo:

```bash
python3 -m planta.simulador --dados dados --passos 3 --intervalo 0 --seed 7
```

| Parte do comando | O que você está pedindo |
|---|---|
| `--dados dados` | salvar os arquivos na pasta `dados` |
| `--passos 3` | executar três ciclos e encerrar |
| `--intervalo 0` | executar sem esperar entre os ciclos |
| `--seed 7` | repetir os sorteios ao repetir as mesmas condições |

A última linha começa com `ciclo=3`. Agora leia os dados gerados:

```bash
python3 tools/inspecionar.py --dados dados
```

Em uma execução inicial com esses parâmetros e sem comandos de atuação, a saída é:

```text
Ciclo: 3
LT-01: 47.004 %
TT-01: 24.25 C
Comando confirmado: 0
```

`LT-01` identifica o nível e `TT-01`, a temperatura. O zero indica que nenhum
comando foi aceito nesta sessão. A semente fixa reproduz as medições; o instante
e a identificação da sessão mudam. Para ver a estrutura completa do arquivo:

```bash
python3 -m json.tool dados/planta.json
```

| Campo que você verá | Como usá-lo |
|---|---|
| `sessao` e `ciclo` | saber se é uma aquisição nova ou um arquivo já processado |
| `timestamp` | mostrar quando a aquisição ocorreu e identificar dados antigos |
| `leituras` | obter tag, valor, unidade e estado de cada medição |
| `atuadores` | saber a atuação que a planta realmente aplicou |
| `ultimo_comando` | conferir qual solicitação já foi aceita |

O arquivo é um **snapshot**, uma fotografia do estado mais recente. Cada ciclo
substitui o conteúdo anterior; três ciclos não significam três documentos no
arquivo. O histórico será uma responsabilidade do projeto, em outro armazenamento.

**Confira antes de continuar:** você consegue localizar o valor do nível e sua
unidade no JSON, e explicar por que o arquivo termina no ciclo 3?

### 3.2. Entender como seu código utilizará esses dados

O controlador C++ deverá abrir `dados/planta.json`, validar seus campos e
representar as medições nos objetos que você criar. Depois, sua política decidirá
a atuação e publicará o comando. A telemetria validada será a entrada do Streamlit.
O controlador recebe medições da planta; ele não precisa sorteá-las novamente.

Execute o esqueleto atual:

```bash
make controlador
```

Ele mostra `CONTROLADOR INCOMPLETO`. Isso é esperado: ainda não lê a aquisição,
não publica `telemetria.json` e não controla a planta. O teste da etapa 01
mostrará o primeiro comportamento que falta implementar. O programa de inspeção
fornecido serve para entender o arquivo; a aquisição em C++ é trabalho da equipe.

### 3.3. Ver uma atuação mudar a planta

Para observar atuação, execute a planta continuamente em um terminal:

```bash
make planta
```

Em outro terminal, na mesma raiz, envie um comando manual e inspecione o arquivo
depois do próximo ciclo. Aguarde cerca de um segundo entre o envio e a inspeção:

```bash
python3 tools/enviar_comando.py --dados dados --bomba 100 --aquecedor 50
python3 tools/inspecionar.py --dados dados
```

Confirme `ultimo_comando` e as novas atuações. Sem comandos novos, a atuação
expira após 5 ciclos. Não execute o comissionador e o controlador automático
simultaneamente: o arquivo de comando deve ter um único escritor. A planta pode
ser encerrada com Ctrl+C. Cada reinício gera outra sessão e invalida comandos antigos.

**O que observar:** a ferramenta informa o id enviado. Depois, `Comando confirmado`
mostra esse id e o nível passa a subir enquanto a bomba está atuando. Se esperar
sem enviar um id novo, a planta zera os atuadores após cinco ciclos. Isso ajuda a
distinguir pedido escrito, pedido aceito e atuação expirada.

## 4. Abrir o esqueleto Streamlit

```bash
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements-dev.txt
make supervisor PYTHON=.venv/bin/python
```

Se o `.venv` atual foi criado no Windows, remova e recrie no WSL:

```bash
rm -rf .venv
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements-dev.txt
```

Se `python3 -m venv` falhar por falta de `ensurepip`, instale os pacotes:

```bash
sudo apt update
sudo apt install -y python3-venv python3-pip
```

A página inicial tem título, diretório e aviso de implementação incompleta.
A equipe desenvolverá a leitura de `telemetria.json`, sem acesso direto à planta.
A variável `POO_DADOS` pode escolher outro diretório para testes e demonstração.
`requirements-dev.txt` instala também as ferramentas de cobertura; a planta
isolada usa apenas a biblioteca padrão. Ao terminar de observar a página,
encerre o comando de Streamlit com Ctrl+C no terminal onde o iniciou.

## 5. Incrementos e testes cumulativos

Integre cada PR antes de abrir a branch seguinte. Parta da main atualizada e
altere `ETAPA_ATUAL` no mesmo incremento, para que a CI da main mantenha as verificações.
`make test` sem `ETAPA` lê esse arquivo; especificar `ETAPA=01`, por exemplo,
permite testar a próxima etapa antes de integrá-la.

| Branch | `ETAPA_ATUAL` | Comando local e da CI | Comportamento verificado |
|---|---|---|---|
| `projeto/00-ambiente` | `00` | `make test ETAPA=00` | planta e build inicial |
| `projeto/01-aquisicao` | `01` | `make test ETAPA=01` | anteriores + aquisição, falhas e testes autorais C++ |
| `projeto/02-controle` | `02` | `make test ETAPA=02` | anteriores + comando e confirmação da planta |
| `projeto/03-supervisor` | `03` | `make test ETAPA=03` | anteriores + tela e testes autorais Python |
| `projeto/04-entrega` | `03` | `make test ETAPA=03` | regressão completa e casos autorais |

Na etapa 03, instale `requirements-dev.txt` e use
`make test ETAPA=03 PYTHON=.venv/bin/python`; o ambiente ativo da CI já tem as
dependências. `AppTest` verifica a tela sem iniciar servidor nem navegador.

As etapas 01–03 falham inicialmente porque o aluno ainda não implementou os
comportamentos. A mensagem `Falta telemetria.json` orienta a primeira aquisição.
O controlador deve aceitar `--dados DIRETORIO --uma-vez`; `--uma-vez` processa uma
aquisição e encerra. A equipe também implementa o laço contínuo para a demonstração.

Fluxo de uma etapa, após integrar a anterior:

```bash
git switch main
git pull --ff-only origin main
git switch -c projeto/01-aquisicao
make test ETAPA=01
```

Depois de implementar, atualizar `ETAPA_ATUAL` e validar, faça commits pequenos,
push para `origin` e abra a PR. A PR inclui saída local, link da CI do commit,
explicação técnica, UML quando mudar e registro do uso de IA.

## 6. Testes que a equipe acrescenta

Cada objeto que você criar precisa de testes que mostrem seu comportamento.
Os contratos fornecidos não substituem os testes das suas classes e políticas.
Para cada responsabilidade, escolha um caso comum, uma fronteira e uma falha
quando aplicáveis. Verifique resultado e estado preservado; não apenas que o código executa.

| Código da equipe | Onde escrever os testes | Como serão executados |
|---|---|---|
| classes C++ em `controlador/` | `tests/cpp/autorais_*.cpp`, com um `main` por arquivo | o Makefile compila e o runner executa os binários |
| objetos Python do supervisor/persistência | `tests/autorais_*.py`, usando `unittest` | o runner descobre e executa os casos |

O Makefile encontra arquivos `.cpp` dentro de `controlador/` e liga os objetos
de implementação aos testes, sem incluir o `main.cpp` do aplicativo. Classes
definidas em `.hpp` também podem ser incluídas pelos testes. Separe a lógica de
domínio da função `main`, para testá-la sem iniciar o programa completo.

Desde a etapa 01, o comando exige ao menos um executável de teste autoral C++;
na etapa 03, exige também casos autorais Python. Essa checagem confirma registro
e execução, sem provar que todas as classes foram cobertas. A matriz de testes
e a revisão do código complementam a automação.

Comece pelo [guia de testes de objetos](docs/TESTES.md), com exemplos completos,
saídas esperadas e um exercício de provocar e corrigir uma falha. Depois rode:

```bash
make test ETAPA=03 PYTHON=.venv/bin/python
make cobertura ETAPA=03 PYTHON=.venv/bin/python
```

Na primeira linha, procure os nomes dos seus testes, além dos testes fornecidos.
A segunda recompila C++ com instrumentação, repete os mesmos testes e produz:

- `build/relatorios/cpp/index.html`: linhas e ramificações do controlador C++;
- `build/relatorios/python/index.html`: linhas e ramificações do Python;
- `build/relatorios/LEIA-ME.md`: etapa e resultado da execução medida.

Abra os HTMLs localmente no navegador. Localize suas classes e métodos e encontre
os caminhos não executados. No relatório Python, separe a planta pronta dos
objetos escritos pela equipe: o percentual total da planta não demonstra que
o seu código foi testado. Na base inicial, C++ pode aparecer com 0% e Streamlit
com 0%, pois esses comportamentos ainda não foram implementados nem exercitados.

Na demonstração, rode `make test`, mostre seus casos passando e explique uma
lacuna do relatório e como investigá-la. Uma condição pode executar e produzir
resultado errado; por isso cobertura alta precisa acompanhar verificações de
resultado. Não há percentual mínimo arbitrário nem promessa de qualidade por
uma métrica isolada. A CI também gera os relatórios, disponíveis como artefato
`cobertura` da execução correspondente ao commit.

### 6.1. Matriz de testes da entrega

A matriz abaixo associa cada objeto/método autoral ao comportamento esperado, ao
teste que o executa, ao tipo de caso e à lacuna conhecida. Ela complementa os
relatórios de cobertura: os testes fornecidos e os exemplos da planta não contam
como cobertura do código da equipe. Preserve estas regressões ao acrescentar
casos de uma etapa nova.

| Objeto/método | Comportamento verificado | Teste | Caso | Lacuna conhecida |
|---|---|---|---|---|
| `LeitorPlanta::ler` | Converte `planta.json` válido e preserva `null`/status; recusa `{}`, `null`, `[]`, versão em texto, timestamp inválido, tag repetida, atuador extra e arquivo ausente | `tests/cpp/autorais_aquisicao.cpp` (blocos 1–2) | comum, fronteira, falha | JSON truncado no meio não tem caso próprio; o parser cobre por exceção |
| `PublicadorTelemetriaArquivo::publicar` | Grava todos os campos, preserva `null`, inclui alarmes e substitui o arquivo anterior | `autorais_aquisicao.cpp` (bloco 3) | comum, fronteira, falha | Falha de escrita (permissão/disco cheio) não é simulada |
| `PublicadorComandoArquivo::publicar` | Grava versão, sessão, id e exatamente dois atuadores | `autorais_controle.cpp` (`testar_comando`) | comum | — |
| `RepositorioEstadoArquivo::carregar/salvar` | Estado ausente, JSON inválido ou sem campos vira vazio; roundtrip; pendente nulo | `autorais_controle.cpp` (`testar_estado`) | comum, fronteira, falha | Campos extras ou tipos trocados não são testados |
| `Histerese::decidir` | Liga nos limites inferiores, desliga nos superiores, mantém o estado na faixa e preserva o estado após recusa | `autorais_controle.cpp` (`testar_histerese`) | comum, fronteira (45/55 e 24/28), falha (ausente/em falha) | Leitura só de temperatura (sem nível) não é testada |
| `Proporcional::decidir` | Satura em erro grande, produz saída proporcional no erro intermediário, zera no alvo/acima e recusa leitura ausente/em falha | `autorais_estrategias.cpp` (`testar_proporcional`) | comum, fronteira (alvo e saturação), falha | Leituras fora de 0–100 e saída fracionária (ex.: 49,5) não são isoladas |
| `registrar_estrategia/criar_estrategia/estrategias_disponiveis` | Registra e cria `proporcional`, mantém `histerese` e devolve a política correta | `autorais_estrategias.cpp` (`testar_registro`) | comum | Nome inexistente em `criar_estrategia` não é testado |
| `GerenciadorComandosPadrao::avaliar` | Primeiro id 1, repete o id no mesmo ciclo, incrementa após confirmação, reinicia por sessão e expira pendente | `autorais_controle.cpp` (`testar_controlador`, `testar_expiracao`); `autorais_arquitetura.cpp` | comum, fronteira, falha | Id regressivo tem só o caso fornecido `test_id_regressivo_nao_substitui_estado` |
| `Controlador::executar/processar` | Primeira execução, reprocessamento idempotente, ciclo novo, sessão nova, dados obsoletos, leitura em falha e entrada inválida (código 3) | `autorais_controle.cpp` (`testar_controlador`, `testar_sem_comando`) | comum, fronteira, falha | Códigos 4 (falha de gravação) e 5 (erro interno) e o modo contínuo não são exercitados |
| `Controlador::decidir` + `LeitorOperador::ler` | Manual prevalece sobre a histerese, retorno ao automático, pedido inválido não derruba o controle, ausência = automático e fora da faixa é recusado | `autorais_operador.cpp` (`testar_leitor`, `testar_controlador`) | comum, fronteira, falha | Pedido manual com aquisição obsoleta não tem caso dedicado |
| `AvaliadorSequencial::avaliar` + regras | Catálogo usa a regra injetada, mantém ordem determinística e produz os alarmes do contrato | `autorais_arquitetura.cpp`; `test_controlador.py` (fornecido) | comum, fronteira | As oito regras não têm um caso por código; a cobertura é indireta |
| `tempo` (`validar_timestamp`, `segundos_do_timestamp`, `idade_dos_dados`, `dados_obsoletos`) | Aceita UTC do contrato, rejeita formato inválido e calcula idade/obsolescência | `autorais_aquisicao.cpp` (timestamp); `autorais_controle.cpp` (`testar_sem_comando`) | comum, falha | `segundos_do_timestamp` com datas extremas não tem caso direto |
| `validacao` (`ler_leituras`, `ler_atuadores`, `ler_motivo_seguro`) | Converte e valida os trechos JSON do contrato | `autorais_aquisicao.cpp` | comum, fronteira, falha | `motivo_seguro` com tipo diferente de string não é testado |
| `Arquivos` (fachada) | Delega leitura, telemetria, comando e estado aos adaptadores | `autorais_aquisicao.cpp`, `autorais_controle.cpp` | comum, fronteira | Não há teste específico da delegação; ela é exercitada pelos testes acima |
| `carregar_telemetria` | Arquivo ausente, JSON inválido e raiz não-objeto devolvem erro sem exceção; telemetria válida devolve documento | `tests/autorais_supervisor.py::TestLeituraTelemetria` | comum, falha | Arquivo sem permissão de leitura não é testado |
| `montar_linhas/montar_grafico` | Preserva tag, valor e unidade; ignora entradas malformadas, não numéricas, NaN e tag vazia | `autorais_supervisor.py::TestApresentacaoTelemetria` (5 casos) | comum, fronteira, falha | — |
| `atualizar_historico/montar_series` | Deduplica por sessão/ciclo, respeita limite, descarta sessão anterior, ignora telemetria inválida e prepara séries por tag | `autorais_supervisor.py` (5 casos) | comum, fronteira | — |
| `calcular_idade/montar_alarmes` | Calcula idade com agora fixo, devolve `None` para timestamp inválido e preserva código/mensagem/severidade | `autorais_supervisor.py` (4 casos) | comum, fronteira, falha | Fuso não-UTC não é testado |
| `registrar_telemetria/contar_amostras` | Grava e deduplica por sessão/ciclo; ignora telemetria inválida | `tests/autorais_historico.py` (2 casos) | comum, fronteira, falha | Banco bloqueado ou corrompido não é simulado |
| `carregar_historico` | Filtra por sessão, preserva ordem e respeita o limite | `autorais_historico.py` (2 casos) | comum, fronteira | — |
| `exportar_csv` | Cabeçalho e valores, CSV vazio, leitura sem valor aparece com campo vazio | `autorais_historico.py` (3 casos) | comum, fronteira | Acentos e vírgulas no CSV não são testados |
| `validar_solicitacao` | Aceita contrato válido e recusa lista, versão/modo errados, atuador faltando, fora da faixa e booleano | `tests/autorais_operacao.py` (1 caso com 6 subTest) | comum, fronteira, falha | — |
| `carregar_solicitacao/salvar_solicitacao` | Ausente não é erro, JSON inválido devolve mensagem, fora do contrato devolve mensagem, gravação atômica sem `.tmp` e valores inválidos não criam arquivo | `autorais_operacao.py` (4 casos) | comum, fronteira, falha | Falha de escrita (disco cheio/permissão) não é simulada |
| `app.py` (`formatar_idade`, `mostrar_atuacao`, `painel`) | Formata idade, monta painel, atuação manual, histórico e botão CSV | `test_supervisor.py` (fornecido, AppTest) | comum | **Lacuna principal:** `app.py` tem 42% de cobertura; painel manual, histórico e CSV não têm teste autoral |

Os testes fornecidos verificam contratos observáveis e integração básica. Eles
não provam a correção do controle, a aplicação de padrões, a qualidade da UML,
a persistência nem o entendimento da equipe. Essas evidências dependem dos
testes autorais, da inspeção do diff e da defesa. Workflows e testes são visíveis
e editáveis no fork; CI verde não substitui a revisão técnica.

### 6.2. Análise de cobertura e lacunas

A leitura detalhada dos relatórios está em
[docs/COBERTURA.md](docs/COBERTURA.md), com a reprodução do comando, as tabelas
por arquivo e a justificativa de cada caminho não exercitado. Resumo da medição
local (08/12/2026, commit `b9b63f0`):

- C++ total: 55,1% de linhas, 30,5% de ramos e 72,3% de funções;
- C++ sem a biblioteca `nlohmann/json.hpp`: 84,7% de linhas, 46,6% de ramos e
  96,6% de funções;
- Python total: 81% de instruções, 72% de ramos e 79% de cobertura combinada;
- `supervisor/app.py`: 42% — a lacuna principal, justificada no documento.

No ambiente local, três testes fornecidos estouraram o timeout sob
instrumentação, então `make cobertura` retornou 1 e os percentuais são um limite
inferior. Os relatórios são gravados mesmo assim. A CI do mesmo commit passou e
publica o artefato `cobertura`; o download exige autenticação.

## 7. Padrões e organização

O controlador concentra as decisões de controle; serialização, arquivos e tela
ficam em fronteiras próprias. Justifique os padrões a partir do problema.

| Técnica/Padrão | Melhor uso | Esforço | Entregável | Limitação |
|---|---|---|---|---|
| Strategy | trocar a política mantendo a aquisição | médio | interface e políticas testadas | exige justificar as variações |
| Command | representar atuações e seus ids | médio | solicitação verificável | não garante aplicação pela planta |
| Repository | separar histórico e apresentação | médio | persistência testável | exige contrato de consulta |
| Observer | notificar mudanças e alarmes | médio | notificações desacopladas | pode duplicar eventos se mal usado |

Comece com Strategy quando variar a política; use Command se a solicitação de
atuação precisar de identidade e rastreio. Para histórico, considere Repository.
O esqueleto não determina sua hierarquia de classes.

### 7.1. Organização em portas e adaptadores

O controlador usa **portas** (interfaces pequenas) e **adaptadores** (arquivo,
memória, relógio). O núcleo `Controlador` não inclui `arquivos.hpp`,
`leitores_arquivo.hpp` nem `nlohmann/json.hpp`: ele recebe tudo em `Dependencias` e
só conhece as abstrações de `portas.hpp`, `estrategia.hpp` e `regras_alarme.hpp`.
A montagem concreta fica toda em `fabrica.cpp`.

```text
main -> fabrica -> Dependencias -> Controlador
                                    |
              +---------------------+---------------------+
              |                     |                     |
        FonteAquisicao      Publicador* / Estado      Estrategia
              |                     |                     |
         LeitorPlanta         ..._Arquivo       Histerese / Proporcional

        FonteSolicitacaoOperador --> LeitorOperador --> operador_comando.json
```

| Princípio | Onde aparece |
|---|---|
| SRP | aquisição em `leitores_arquivo`, telemetria/comando em `publicadores_arquivo`, estado em repositório e relógio no composition root; `GerenciadorComandos` cuida só de ids |
| OCP | política nova, alarme novo, origem nova e destino novo entram como classe nova |
| LSP | todas as implementações devolvem os mesmos tipos e usam `nullopt` para “sem decisão” |
| ISP | `FonteAquisicao`, `PublicadorTelemetria`, `PublicadorComando`, `RepositorioEstado`, `Relogio` e `GerenciadorComandos` são interfaces pequenas |
| DIP | `Controlador` depende de `Dependencias`; classes concretas só em `fabrica.cpp` |

Para acrescentar código sem apagar nada:

| Necessidade | O que implementar | Registro |
|---|---|---|
| Política nova | classe que herda `Estrategia` | `registrar_estrategia("nome", ...)` no próprio `.cpp`; use `--estrategia nome` |
| Alarme novo | classe que herda `RegraAlarme` | uma linha em `criar_regras_padrao()` |
| Protocolo de ids novo | classe que herda `GerenciadorComandos` | montagem em `fabrica.cpp` |
| Origem nova | classe que herda `FonteAquisicao` | montagem em `fabrica.cpp` |
| Saída nova | `PublicadorTelemetria` ou `PublicadorComando` | montagem em `fabrica.cpp` |
| Estado em outro lugar | classe que herda `RepositorioEstado` | montagem em `fabrica.cpp` |
| Pedido do operador | classe que herda `FonteSolicitacaoOperador` | montagem em `fabrica.cpp` |
| Tempo de teste | classe que herda `Relogio` | injetar em `Dependencias` |

`tests/cpp/autorais_arquitetura.cpp` demonstra a injeção com objetos em memória:
uma `EstrategiaFixa` e uma `RegraFixa` são usadas pelo mesmo `Controlador`, sem
arquivos e sem alterar as classes existentes.

### 7.2. Recursos além da etapa mínima

- **Duas políticas reais:** `histerese` (padrão) e `proporcional`, escolhidas por
  `--estrategia`; ambas testadas em `tests/cpp/autorais_estrategias.cpp`.
- **Atuação pelo supervisor:** a tela mostra os atuadores observados e permite
  publicar `operador_comando.json` em modo manual ou automático. O controlador
  valida e continua sendo o único escritor de `comando_planta.json`.
- **Histórico SQLite:** o supervisor grava `historico.db` (deduplicado por
  sessão/ciclo) e desenha o histórico a partir dele.
- **Exportação CSV:** a tela oferece o histórico completo em CSV, uma linha por
  leitura, incluindo falhas com valor vazio.

### 7.3. Modelagem UML

A modelagem da entrega está em [docs/UML.md](docs/UML.md), com:

- diagrama de classes do controlador (portas, adaptadores, políticas e regras de
  alarme);
- diagrama de componentes do supervisor e dos arquivos;
- diagrama de sequência de um ciclo do controlador;
- tabela de decisões de modelagem (Strategy, Command, portas e adaptadores).

A fonte editável em PlantUML fica em
[docs/uml/classes.puml](docs/uml/classes.puml). O diagrama ASCII da seção 7.1
continua servindo como visão rápida do fluxo; o UML detalha as relações entre as
classes.

## 8. Diagnóstico

- Arquivo ausente: execute a planta e confirme o diretório de trabalho.
- Comando rejeitado: confira sessão, id, chaves e percentuais no contrato.
- Atuadores voltam a zero: a validade é contada em ciclos; gere comandos novos
  somente após novas aquisições e respeite o intervalo da planta.
- Dados repetidos: sessão/ciclo identificam o snapshot; não duplique o histórico.
- Biblioteca JSON C++ ausente: documente sua escolha e instalação no README e CI.

Consulte [o contrato completo](docs/CONTRATO.md) antes de alterar a comunicação.
