# Modelagem UML do projeto

Este documento concentra os diagramas da entrega. O diagrama de classes usa
Mermaid (renderizado pelo GitHub) e também está disponível em PlantUML, em
[uml/classes.puml](uml/classes.puml). O README traz uma visão geral e aponta
para cá.

Os diagramas mostram apenas as relações que existem no código. Estruturas de
domínio (`Aquisicao`, `Comando`, `EstadoControlador` etc.) aparecem como classes
de dados; as portas aparecem como interfaces; os adaptadores aparecem ligados à
porta que implementam.

## 1. Diagrama de classes — controlador

```mermaid
classDiagram
    direction LR

    class Controlador {
        -Dependencias dependencias_
        +Controlador(Dependencias)
        +Controlador(string pasta)
        +executar(bool uma_vez, double intervalo, double obsolescencia) int
        -processar(double obsolescencia) int
        -decidir(Aquisicao aquisicao) optional~Atuadores~
    }

    class Dependencias {
        +FonteAquisicao aquisicao
        +PublicadorTelemetria telemetria
        +PublicadorComando comando
        +RepositorioEstado estado
        +Estrategia estrategia
        +GerenciadorComandos comandos
        +AvaliadorAlarmes alarmes
        +Relogio relogio
        +FonteSolicitacaoOperador operador
    }

    class FonteAquisicao {
        <<interface>>
        +ler() Aquisicao
    }

    class PublicadorTelemetria {
        <<interface>>
        +publicar(Aquisicao aquisicao, vector~Alarme~ alarmes)
    }

    class PublicadorComando {
        <<interface>>
        +publicar(Comando comando)
    }

    class RepositorioEstado {
        <<interface>>
        +carregar() EstadoControlador
        +salvar(EstadoControlador estado)
    }

    class Estrategia {
        <<interface>>
        +decidir(Aquisicao aquisicao) optional~Atuadores~
    }

    class GerenciadorComandos {
        <<interface>>
        +avaliar(EstadoControlador estado, Aquisicao aquisicao, optional~Atuadores~ decisao, bool obsoleto) Resultado
    }

    class AvaliadorAlarmes {
        <<interface>>
        +avaliar(Aquisicao aquisicao, double obsolescencia, long long agora) vector~Alarme~
    }

    class Relogio {
        <<interface>>
        +agora_em_segundos() long long
    }

    class FonteSolicitacaoOperador {
        <<interface>>
        +ler() optional~SolicitacaoOperador~
    }

    class RegraAlarme {
        <<interface>>
        +avaliar(Aquisicao aquisicao, double obsolescencia, long long agora) optional~Alarme~
    }

    class LeitorPlanta {
        -string pasta_
        +ler() Aquisicao
    }

    class LeitorOperador {
        -string pasta_
        +ler() optional~SolicitacaoOperador~
    }

    class PublicadorTelemetriaArquivo {
        -string pasta_
        +publicar(Aquisicao aquisicao, vector~Alarme~ alarmes)
    }

    class PublicadorComandoArquivo {
        -string pasta_
        +publicar(Comando comando)
    }

    class RepositorioEstadoArquivo {
        -string pasta_
        +carregar() EstadoControlador
        +salvar(EstadoControlador estado)
    }

    class RelogioSistema {
        +agora_em_segundos() long long
    }

    class Histerese {
        -Atuadores atuais_
        +decidir(Aquisicao aquisicao) optional~Atuadores~
    }

    class Proporcional {
        +decidir(Aquisicao aquisicao) optional~Atuadores~
    }

    class GerenciadorComandosPadrao {
        +avaliar(EstadoControlador estado, Aquisicao aquisicao, optional~Atuadores~ decisao, bool obsoleto) Resultado
    }

    class AvaliadorSequencial {
        -vector~RegraAlarme~ regras_
        +avaliar(Aquisicao aquisicao, double obsolescencia, long long agora) vector~Alarme~
    }

    class RegraNivelBaixo
    class RegraNivelAlto
    class RegraTemperaturaBaixa
    class RegraTemperaturaAlta
    class RegraLeituraFalha
    class RegraLeituraAusente
    class RegraComandoRejeitado
    class RegraDadosObsoletos

    class Arquivos {
        -LeitorPlanta leitor_
        -PublicadorTelemetriaArquivo telemetria_
        -PublicadorComandoArquivo comando_
        -RepositorioEstadoArquivo estado_
        +ler_planta() Aquisicao
        +gravar_telemetria(Aquisicao aquisicao, vector~Alarme~ alarmes)
        +gravar_comando(Comando comando)
        +carregar_estado() EstadoControlador
        +salvar_estado(EstadoControlador estado)
    }

    class Fabrica {
        <<composition root>>
        +dependencias_padrao(string pasta, string estrategia) Dependencias
    }

    class RegistroEstrategias {
        <<module>>
        +registrar_estrategia(string nome, FabricaEstrategia fabrica)
        +criar_estrategia(string nome) Estrategia
        +estrategias_disponiveis() vector~string~
    }

    class Atuadores {
        +double bomba
        +double aquecedor
    }

    class Leitura {
        +string tag
        +string tipo
        +optional~double~ valor
        +string unidade
        +string status
    }

    class Aquisicao {
        +int versao
        +string sessao
        +int ciclo
        +string timestamp
        +vector~Leitura~ leituras
        +Atuadores atuadores
        +int ultimo_comando
        +optional~string~ erro_comando
        +optional~string~ motivo_seguro
    }

    class Alarme {
        +string codigo
        +string mensagem
        +string severidade
    }

    class Comando {
        +int versao
        +string sessao
        +int id
        +Atuadores atuadores
    }

    class EstadoControlador {
        +int versao
        +string sessao
        +int ultimo_ciclo_processado
        +int ultimo_id_confirmado
        +optional~int~ id_pendente
        +int ciclo_emissao
        +optional~Atuadores~ atuadores_pendentes
    }

    class SolicitacaoOperador {
        +bool manual
        +Atuadores atuadores
    }

    Controlador *-- Dependencias
    Dependencias o-- FonteAquisicao
    Dependencias o-- PublicadorTelemetria
    Dependencias o-- PublicadorComando
    Dependencias o-- RepositorioEstado
    Dependencias o-- Estrategia
    Dependencias o-- GerenciadorComandos
    Dependencias o-- AvaliadorAlarmes
    Dependencias o-- Relogio
    Dependencias o-- FonteSolicitacaoOperador

    Controlador ..> Aquisicao : le
    Controlador ..> Comando : publica
    Controlador ..> EstadoControlador : reconcilia

    FonteAquisicao <|.. LeitorPlanta
    FonteSolicitacaoOperador <|.. LeitorOperador
    PublicadorTelemetria <|.. PublicadorTelemetriaArquivo
    PublicadorComando <|.. PublicadorComandoArquivo
    RepositorioEstado <|.. RepositorioEstadoArquivo
    Relogio <|.. RelogioSistema
    Estrategia <|.. Histerese
    Estrategia <|.. Proporcional
    GerenciadorComandos <|.. GerenciadorComandosPadrao
    AvaliadorAlarmes <|.. AvaliadorSequencial

    AvaliadorSequencial *-- RegraAlarme
    RegraAlarme <|.. RegraNivelBaixo
    RegraAlarme <|.. RegraNivelAlto
    RegraAlarme <|.. RegraTemperaturaBaixa
    RegraAlarme <|.. RegraTemperaturaAlta
    RegraAlarme <|.. RegraLeituraFalha
    RegraAlarme <|.. RegraLeituraAusente
    RegraAlarme <|.. RegraComandoRejeitado
    RegraAlarme <|.. RegraDadosObsoletos

    Arquivos *-- LeitorPlanta
    Arquivos *-- PublicadorTelemetriaArquivo
    Arquivos *-- PublicadorComandoArquivo
    Arquivos *-- RepositorioEstadoArquivo

    Fabrica ..> Dependencias : monta
    RegistroEstrategias ..> Estrategia : cria

    Aquisicao *-- Leitura
    Aquisicao *-- Atuadores
    Comando *-- Atuadores
    EstadoControlador *-- Atuadores
    SolicitacaoOperador *-- Atuadores
    AvaliadorAlarmes ..> Alarme : produz
```

### Leitura do diagrama

- `Controlador` depende só de `Dependencias`, que guarda as portas. Nenhum
  adaptador concreto aparece dentro do núcleo.
- `Histerese` e `Proporcional` implementam `Estrategia`; trocar a política não
  altera o `Controlador` (Strategy + OCP).
- `AvaliadorSequencial` percorre uma coleção de `RegraAlarme`. As oito regras
  concretas ficam no mesmo módulo, mas cada uma é uma classe independente.
- `LeitorPlanta`, `LeitorOperador`, `Publicador*Arquivo`,
  `RepositorioEstadoArquivo` e `RelogioSistema` são adaptadores; `Fabrica` é o
  único ponto que os instancia.
- `Arquivos` é a fachada de compatibilidade: ela delega aos mesmos adaptadores,
  sem duplicar implementação.
- `Comando` carrega identidade (`id`) e sessão, o que permite a reconciliação
  verificável feita por `GerenciadorComandosPadrao`.

## 2. Diagrama de componentes — supervisor e arquivos

```mermaid
flowchart LR
    subgraph SUP["Supervisor — Streamlit"]
        APP["app.py<br/>painel, histórico e pedido"]
        TEL["telemetria.py<br/>leitura e apresentação"]
        HIS["historico.py<br/>SQLite e CSV"]
        OPE["operacao.py<br/>operador_comando.json"]
    end

    SIM["planta/simulador.py"]
    CTRL["Controlador (C++)"]
    TELEM[("telemetria.json")]
    CMD[("comando_planta.json")]
    OPER[("operador_comando.json")]
    DB[("historico.db")]
    CSV["historico.csv"]

    SIM -- "planta.json" --> CTRL
    CTRL -- "comando_planta.json" --> SIM
    CTRL -- "telemetria.json" --> TELEM
    TELEM --> TEL
    APP --> TEL
    APP --> HIS
    APP --> OPE
    HIS --> DB
    HIS --> CSV
    OPE --> OPER
    OPER --> CTRL
```

O supervisor não escreve `comando_planta.json`: ele grava apenas
`operador_comando.json` e o SQLite. O controlador continua sendo o único
escritor do comando da planta.

## 3. Diagrama de sequência — um ciclo do controlador

```mermaid
sequenceDiagram
    autonumber
    participant M as main
    participant F as Fabrica
    participant C as Controlador
    participant A as FonteAquisicao
    participant E as Estrategia
    participant O as FonteSolicitacaoOperador
    participant G as GerenciadorComandos
    participant R as RepositorioEstado
    participant P as Publicadores

    M->>F: dependencias_padrao(pasta, estrategia)
    F-->>M: Dependencias
    M->>C: executar(uma_vez, intervalo, obsolescencia)
    C->>A: ler()
    alt leitura invalida
        A--xC: excecao
        C-->>M: 3 (entrada invalida)
    else leitura valida
        A-->>C: Aquisicao
        C->>E: decidir(aquisicao)
        E-->>C: optional~Atuadores~
        C->>O: ler()
        O-->>C: optional~SolicitacaoOperador~
        Note over C: pedido manual válido substitui a política
        C->>G: avaliar(estado, aquisicao, decisao, obsoleto)
        G-->>C: Resultado(estado, comando)
        C->>R: salvar(resultado.estado)
        opt há comando
            C->>P: publicar(comando)
        end
        C->>P: publicar(telemetria, alarmes)
        C-->>M: 0
    end
```

## 4. Decisões de modelagem

| Decisão | Motivo | Onde aparece |
|---|---|---|
| Strategy | trocar a política de controle sem tocar na aquisição nem no `Controlador` | `Estrategia`, `Histerese`, `Proporcional` |
| Strategy para alarmes | acrescentar um alarme sem editar as regras existentes | `RegraAlarme`, `AvaliadorSequencial` |
| Portas e adaptadores | separar o núcleo dos arquivos e permitir testes em memória | `portas.hpp`, `Dependencias`, `fabrica.cpp` |
| Command | dar identidade e rastreio à solicitação de atuação | `Comando`, `GerenciadorComandosPadrao` |
| Fachada | preservar a API antiga de `Arquivos` sem concentrar implementação | `Arquivos` |
| Histórico derivado | manter o SQLite apenas como leitura do supervisor, nunca como decisão de controle | `supervisor/historico.py` |

O diagrama não usa herança entre regras de negócio nem entre políticas: a
variação fica nas interfaces. Estruturas de dados são `struct`s sem
comportamento, o que mantém a modelagem próxima do contrato JSON.
