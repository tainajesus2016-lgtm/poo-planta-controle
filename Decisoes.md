# Registro de Decisões de Projeto

## Sistema de Controle e Supervisão de uma Planta de Tanque

Este documento apresenta as decisões de modelagem e arquitetura adotadas no desenvolvimento do projeto, considerando a implementação do controlador em C++, a planta simulada em Python e o supervisório desenvolvido com Streamlit.

## 1. Separação do sistema em três processos

**Decisão:** Organizar o sistema em três processos independentes: planta simulada, controlador e supervisório.

**Motivo:** Cada processo possui uma responsabilidade definida. A planta produz as aquisições e aplica as atuações, o controlador valida os dados e decide os comandos, e o supervisório apresenta as informações e recebe solicitações do operador.

**Onde aparece:** `planta/simulador.py`, diretório `controlador/` e diretório `supervisor/`.

## 2. Comunicação por arquivos JSON

**Decisão:** Utilizar arquivos JSON para a comunicação entre os processos.

**Motivo:** Definir um formato comum para a troca de informações entre os programas desenvolvidos em Python e C++.

**Onde aparece:** `dados/planta.json`, `dados/comando_planta.json`, `dados/telemetria.json`, `dados/controlador_estado.json` e `dados/operador_comando.json`.

## 3. Um único escritor para cada arquivo

**Decisão:** Cada arquivo de comunicação possui um único processo responsável pela escrita.

**Motivo:** Evitar que diferentes processos alterem simultaneamente o mesmo arquivo e manter claras as responsabilidades de cada componente.

**Onde aparece:**

- Planta: escreve `planta.json`.
- Controlador: escreve `comando_planta.json`, `telemetria.json` e `controlador_estado.json`.
- Supervisório: escreve `operador_comando.json`.

## 4. Utilização de contratos para a comunicação

**Decisão:** Definir contratos para os dados enviados e recebidos pelos componentes.

**Motivo:** Estabelecer os campos, tipos, valores permitidos e responsabilidades de cada arquivo, permitindo validar as informações antes de utilizá-las.

**Onde aparece:** `docs/CONTRATO.md` e `docs/CONTRATO_CONTROLADOR.md`.

## 5. Separação do núcleo do controlador por portas e adaptadores

**Decisão:** Utilizar interfaces para separar o núcleo do controlador das implementações concretas de leitura, escrita, estado e tempo.

**Motivo:** Permitir que o controlador trabalhe com abstrações, sem depender diretamente dos mecanismos de arquivos.

**Onde aparece:** `controlador/portas.hpp`, `controlador/fabrica.cpp` e `controlador/controlador.cpp`.

As portas incluem `FonteAquisicao`, `PublicadorTelemetria`, `PublicadorComando`, `RepositorioEstado`, `Relogio` e `GerenciadorComandos`.

Os adaptadores concretos incluem `LeitorPlanta`, `PublicadorTelemetriaArquivo`, `PublicadorComandoArquivo`, `RepositorioEstadoArquivo` e `RelogioSistema`.

## 6. Utilização do padrão Strategy para o controle

**Decisão:** Utilizar o padrão Strategy para implementar diferentes políticas de controle.

**Motivo:** Permitir a troca da política de controle sem modificar a aquisição nem a classe principal `Controlador`.

**Onde aparece:** `controlador/estrategia.hpp`, `controlador/estrategia.cpp` e `controlador/registro_estrategias.cpp`.

As estratégias implementadas são:

- `Histerese`: mantém a decisão anterior entre os limites de acionamento e desligamento.
- `Proporcional`: calcula a saída utilizando alvo e ganho fixos, limitando o resultado entre 0 e 100.

## 7. Utilização de regras independentes para alarmes

**Decisão:** Organizar a avaliação dos alarmes por meio da interface `RegraAlarme` e de regras específicas.

**Motivo:** Permitir acrescentar regras de alarme sem precisar modificar as regras já existentes.

**Onde aparece:** `controlador/regras_alarme.hpp` e `controlador/regras_alarme.cpp`.

As regras são organizadas pelo `AvaliadorSequencial`, que reúne os resultados das avaliações.

## 8. Utilização do padrão Command

**Decisão:** Representar as solicitações de atuação por meio da estrutura `Comando`, contendo identificação, sessão e valores dos atuadores.

**Motivo:** Permitir identificar e acompanhar os comandos enviados à planta, verificando se foram confirmados.

**Onde aparece:** `controlador/gerenciador_comandos.hpp`, `controlador/gerenciador_comandos_padrao.cpp` e `controlador/estruturas.hpp`.

## 9. Persistência do estado do controlador

**Decisão:** Manter o estado do controlador em `controlador_estado.json`, utilizando o `RepositorioEstadoArquivo`.

**Motivo:** Preservar informações sobre o último ciclo processado, o último comando confirmado e os comandos pendentes, permitindo reconciliar as atuações entre execuções.

**Onde aparece:** `controlador/repositorio_estado_arquivo.cpp` e `controlador/estruturas.hpp`.

## 10. Utilização da classe Fabrica

**Decisão:** Concentrar na classe `Fabrica` a criação e a configuração das dependências concretas do controlador.

**Motivo:** Manter a instanciação dos adaptadores fora do núcleo do controlador.

**Onde aparece:** `controlador/fabrica.cpp`.

A fábrica monta as dependências utilizadas pelo `Controlador`, incluindo aquisição, publicadores, repositório, estratégia, regras de alarme e relógio.

## 11. Utilização da classe Arquivos como fachada

**Decisão:** Manter a classe `Arquivos` como uma fachada para os adaptadores de arquivos.

**Motivo:** Preservar a API anterior de acesso aos arquivos, delegando as operações aos adaptadores existentes sem duplicar suas implementações.

**Onde aparece:** `controlador/arquivos.cpp` e `controlador/arquivos.hpp`.

## 12. Separação entre decisão e atuação efetiva

**Decisão:** Diferenciar o comando solicitado pelo controlador da atuação efetivamente aplicada pela planta.

**Motivo:** A publicação de um arquivo de comando não significa que a planta já executou a atuação. A confirmação ocorre por meio das informações retornadas pela própria planta.

**Onde aparece:** `planta.json`, `comando_planta.json`, `controlador_estado.json` e `controlador/gerenciador_comandos_padrao.cpp`.

## 13. Utilização do SQLite no histórico do supervisório

**Decisão:** Utilizar SQLite para armazenar o histórico de medições no supervisório.

**Motivo:** Manter registros das aquisições, permitindo consultar o histórico sem depender apenas do último snapshot produzido pela planta.

**Onde aparece:** `supervisor/historico.py`, com armazenamento em `historico.db`.

Os registros são identificados por sessão e ciclo para evitar duplicações. O histórico também pode ser exportado em CSV.

O SQLite é utilizado pelo supervisório para histórico e não como fonte das decisões de controle.

## 14. Separação das responsabilidades do supervisório

**Decisão:** Dividir as responsabilidades do supervisório entre os módulos de apresentação, telemetria, histórico e operação.

**Motivo:** Evitar concentrar todas as funcionalidades em um único arquivo.

**Onde aparece:**

- `supervisor/app.py`: interface principal.
- `supervisor/telemetria.py`: leitura e apresentação da telemetria.
- `supervisor/historico.py`: armazenamento e exportação do histórico.
- `supervisor/operacao.py`: solicitação de operação manual ou automática.

## 15. Utilização de injeção de dependências nos testes

**Decisão:** Permitir fornecer implementações diferentes das dependências do controlador.

**Motivo:** Possibilitar testar o núcleo do controlador utilizando objetos em memória, sem depender dos arquivos e adaptadores concretos.

**Onde aparece:** `Dependencias`, `controlador/fabrica.cpp` e `tests/cpp/autorais_arquitetura.cpp`.

## 16. Escrita atômica dos arquivos

**Decisão:** Gravar primeiro em um arquivo temporário e depois substituir o arquivo de destino por renomeação.

**Motivo:** Evitar que outro processo leia um arquivo enquanto ele está sendo gravado parcialmente.

**Onde aparece:** Contrato do controlador em `docs/CONTRATO_CONTROLADOR.md` e implementações de escrita de arquivos.

## 17. Testes automatizados e cobertura

**Decisão:** Utilizar testes automatizados em C++ e Python e realizar análise de cobertura.

**Motivo:** Verificar o comportamento dos componentes e identificar partes do código que ainda não foram exercitadas pelos testes.

**Onde aparece:** `tests/`, `tools/testar.py`, `tools/cobertura.py` e `docs/COBERTURA.md`.

## 18. Documentação UML

**Decisão:** Documentar a estrutura do sistema por meio de diagramas UML em Mermaid e PlantUML.

**Motivo:** Representar as classes, componentes, relações e sequência de execução do controlador.

**Onde aparece:** `docs/UML.md` e `docs/uml/classes.puml`.

## Considerações finais

As decisões de projeto foram organizadas para manter a separação de responsabilidades entre a planta, o controlador e o supervisório.

A arquitetura utiliza interfaces, adaptadores, Strategy, Command, regras independentes de alarme e uma fábrica para montagem das dependências. Também define contratos de comunicação, persistência do estado do controlador, histórico no supervisório e testes automatizados.

Essas decisões correspondem à organização e à modelagem documentadas na implementação do projeto.
