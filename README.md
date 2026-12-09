# Sistema de Controle e Supervisão de uma Planta de Tanque com Bomba e Aquecedor

Projeto desenvolvido na disciplina de Programação Orientada a Objetos (POO), utilizando C++ e Python, com o objetivo de implementar um sistema de aquisição de dados, controle automático e supervisão de uma planta simulada de tanque.

O sistema integra uma planta simulada, um controlador desenvolvido em C++ e um supervisório desenvolvido em Python com Streamlit. Os processos se comunicam por meio de arquivos JSON, permitindo a troca de informações sobre medições, comandos, atuações e alarmes.

## 1. Objetivo do projeto

Desenvolver um sistema capaz de acompanhar as condições de uma planta simulada, processar as medições recebidas, tomar decisões de controle e apresentar as informações de funcionamento ao operador.

O projeto contempla:

- Aquisição e validação de dados da planta.
- Processamento das medições pelo controlador.
- Controle automático por diferentes estratégias.
- Envio e confirmação de comandos de atuação.
- Monitoramento de nível e temperatura.
- Identificação e apresentação de alarmes.
- Supervisão por meio de uma interface gráfica.
- Armazenamento de histórico e exportação de dados.

## 2. Arquitetura do sistema

O projeto é dividido em três partes principais:

| Componente | Tecnologia | Responsabilidade |
|---|---|---|
| Planta simulada | Python | Gerar medições e aplicar os comandos recebidos. |
| Controlador | C++17 | Validar aquisições, executar estratégias de controle e publicar comandos e telemetria. |
| Supervisório | Python / Streamlit | Apresentar medições, alarmes, histórico e permitir solicitações de operação. |

### Fluxo de comunicação

```text
          PLANTA SIMULADA
               Python
                 |
                 | planta.json
                 v
          CONTROLADOR
              C++17
                 |
          +------+------+
          |             |
          v             v
 comando_planta.json  telemetria.json
          |             |
          v             v
       PLANTA       SUPERVISÓRIO
                    Streamlit
                         |
                 Histórico e alarmes
                 Solicitações do operador
```

A comunicação entre os componentes utiliza arquivos JSON. Cada arquivo possui um responsável pela escrita, evitando que diferentes processos alterem o mesmo arquivo simultaneamente.

## 3. Tecnologias utilizadas

- **C++17:** implementação do controlador.
- **Python:** simulação da planta e desenvolvimento do supervisório.
- **Streamlit:** interface de supervisão.
- **JSON:** comunicação e troca de dados entre os processos.
- **SQLite:** armazenamento do histórico de medições.
- **GNU Make:** compilação e execução dos testes.
- **Git e GitHub:** versionamento e gerenciamento do projeto.
- **Mermaid e PlantUML:** documentação dos diagramas UML.

## 4. Funcionalidades implementadas

### 4.1. Aquisição e validação

O controlador realiza a leitura dos dados produzidos pela planta, verificando a estrutura, os tipos e a validade das informações recebidas.

São tratados casos como arquivos ausentes, dados inválidos, leituras em falha e informações desatualizadas.

### 4.2. Estratégias de controle

Foram implementadas duas estratégias:

- **Histerese:** realiza o controle considerando limites inferiores e superiores, evitando mudanças constantes de atuação.
- **Proporcional:** calcula a atuação de acordo com a diferença entre a medição e o valor de referência.

As estratégias podem ser selecionadas pelo controlador, permitindo utilizar diferentes políticas sem modificar o núcleo de controle.

### 4.3. Comandos e atuação

O controlador publica comandos para a planta, identificados por sessão e número de identificação.

A planta confirma os comandos efetivamente aceitos, permitindo diferenciar uma solicitação enviada de uma atuação realmente aplicada.

O sistema também possui gerenciamento de estado, controle de comandos pendentes e expiração de atuações.

### 4.4. Alarmes

O sistema utiliza regras de alarme para avaliar as condições da planta.

São consideradas situações relacionadas a:

- Nível baixo e nível alto.
- Temperatura baixa e temperatura alta.
- Leituras ausentes ou em falha.
- Comandos rejeitados.
- Dados desatualizados.

Os alarmes são organizados por código, mensagem e severidade.

### 4.5. Supervisório

A interface desenvolvida com Streamlit permite acompanhar as informações recebidas pelo controlador.

Entre os recursos implementados estão:

- Visualização das medições de nível e temperatura.
- Apresentação dos estados e alarmes.
- Visualização das atuações observadas.
- Solicitação de operação manual ou retorno ao modo automático.
- Consulta ao histórico de medições.
- Exportação do histórico em CSV.

### 4.6. Histórico e persistência

O supervisório utiliza SQLite para armazenar as medições recebidas.

O registro considera a sessão e o ciclo da planta para evitar duplicação de informações. O histórico pode ser consultado na interface e exportado em CSV.

## 5. Organização e padrões de projeto

A implementação utiliza princípios de orientação a objetos para separar responsabilidades e facilitar a manutenção e a ampliação do sistema.

| Padrão ou princípio | Aplicação no projeto |
|---|---|
| Strategy | Permite alternar entre as estratégias Histerese e Proporcional. |
| Command | Representa os comandos enviados à planta, com identificação e confirmação. |
| Repository | Separa o armazenamento e a consulta do estado e do histórico. |
| Portas e adaptadores | Separa as regras do controlador dos mecanismos concretos de entrada e saída. |
| Injeção de dependências | Permite fornecer implementações diferentes ao controlador, facilitando os testes. |
| SRP | Separa responsabilidades de aquisição, controle, persistência e apresentação. |
| DIP | Mantém o núcleo do controlador dependente de abstrações. |

## 6. Testes e validação

O projeto possui testes automatizados em C++ e Python, incluindo testes de aquisição, estratégias de controle, comandos, alarmes, validação, persistência e supervisório.

Resultado registrado na execução dos testes:

```text
Ran 49 tests in 25.734s

OK

Resumo: PASSOU;
5 executáveis autorais C++ e 30 casos autorais Python.
```

A execução utiliza o Makefile e a estrutura de testes fornecida pelo projeto.

Para executar os testes:

```bash
make test ETAPA=03
```

Para gerar os relatórios de cobertura:

```bash
make cobertura ETAPA=03 PYTHON=.venv/bin/python
```

### 6.1. Análise de cobertura

A análise de cobertura foi realizada para identificar os caminhos executados e as partes que ainda possuem lacunas de teste.

Resultados registrados na medição local:

| Código | Linhas | Ramos | Funções |
|---|---:|---:|---:|
| C++ total | 55,1% | 30,5% | 72,3% |
| C++ sem biblioteca JSON de terceiros | 84,7% | 46,6% | 96,6% |
| Python total | 81,1% | 71,7% | — |

A interface `supervisor/app.py` apresentou 42% de cobertura, sendo a principal lacuna identificada.

Os percentuais devem ser interpretados considerando que a biblioteca `nlohmann/json.hpp` é de terceiros e que três testes fornecidos excederam o tempo limite durante a instrumentação local. A análise detalhada e as justificativas estão disponíveis em `docs/COBERTURA.md`.

## 7. Documentação

A documentação complementar do projeto está organizada nos seguintes arquivos:

- `docs/CONTRATO.md`: especificação da comunicação entre a planta, o controlador e o supervisório.
- `docs/UML.md`: diagramas de classes, componentes e sequência, além das decisões de modelagem.
- `docs/uml/classes.puml`: fonte editável do diagrama de classes em PlantUML.
- `docs/COBERTURA.md`: análise dos resultados de cobertura e justificativa das lacunas de testes.

## 8. Execução do projeto

Os comandos devem ser executados no terminal Linux ou WSL, a partir da pasta raiz do projeto.

### Requisitos

- Python 3.12 ou superior.
- Compilador C++17.
- GNU Make.

### Preparação do ambiente Python

```bash
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements-dev.txt
```

### Compilação e testes

```bash
make build
make test ETAPA=03 PYTHON=.venv/bin/python
```

### Execução da planta

```bash
make planta
```

### Execução do controlador

```bash
make controlador
```

### Execução do supervisório

```bash
make supervisor PYTHON=.venv/bin/python
```

A planta e os processos que dependem dela devem ser executados em terminais separados, a partir da raiz do projeto.

## 9. Considerações finais

O projeto reúne conceitos de programação orientada a objetos, arquitetura de software, comunicação entre processos, controle automático e supervisão.

A implementação demonstra a integração entre C++ e Python em um sistema de controle simulado, com separação de responsabilidades, utilização de abstrações, estratégias intercambiáveis, persistência de dados e testes automatizados.

O desenvolvimento também permitiu aplicar conceitos de engenharia de software, como organização modular, documentação UML, versionamento e validação do comportamento do sistema.
