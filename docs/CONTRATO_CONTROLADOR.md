# Contrato local do controlador — versão 1

Este documento complementa [o contrato da planta](CONTRATO.md). O contrato da
planta continua sendo a autoridade sobre `planta.json`; aqui definimos como o
controlador lê, valida, decide e publica.

O controlador é o único escritor de `telemetria.json`, `comando_planta.json` e
`controlador_estado.json`. Ele nunca escreve `planta.json` e nunca lê
`comando_planta.json` como se fosse uma decisão sua.

> **Ambiente de execução:** os testes deste projeto são executados no terminal
> WSL (Ubuntu), a partir da raiz do projeto, com `make`, `g++` e `python3`.
> Use `make test ETAPA=NN PYTHON=python3`; o `python3.15` é específico do
> ambiente Windows e não existe no WSL.

```text
planta.json --> controlador --> telemetria.json --> supervisor
                    |
                    +--> comando_planta.json --> planta
                    |
                    +--> controlador_estado.json (uso interno)
```

## 1. Arquivos e responsabilidades

| Arquivo em `dados/` | Escritor | Leitor | Conteúdo |
|---|---|---|---|
| `planta.json` | planta | controlador | última aquisição e confirmação da atuação |
| `telemetria.json` | controlador | supervisor | aquisição validada, estados e alarmes |
| `comando_planta.json` | controlador | planta | próxima atuação solicitada |
| `controlador_estado.json` | controlador | controlador | último ciclo processado, ids e comando pendente |
| `operador_comando.json` | supervisor | controlador | pedido manual ou retorno ao automático (extensão) |

Cada arquivo tem um único escritor. O supervisor não grava comandos diretamente
na planta nem decide o controle: ele apenas publica o pedido em
`operador_comando.json`; o controlador valida e decide.

## 2. Linha de comando

```text
controlador --dados DIRETORIO [--uma-vez] [--intervalo SEGUNDOS]
            [--obsolescencia SEGUNDOS] [--estrategia NOME]
controlador --ajuda
```

| Opção | Significado | Padrão |
|---|---|---|
| `--dados DIRETORIO` | pasta que contém `planta.json` | `dados` |
| `--uma-vez` | processa uma aquisição e encerra | desligado |
| `--intervalo SEGUNDOS` | espera entre leituras no modo contínuo | `1` |
| `--obsolescencia SEGUNDOS` | idade máxima aceitável da aquisição | `10` |
| `--estrategia NOME` | política de controle registrada | `histerese` |
| `--ajuda` | mostra o uso e encerra | — |

### Códigos de saída

| Código | Significado |
|---|---|
| `0` | execução bem-sucedida |
| `2` | argumento inválido ou uso incorreto |
| `3` | `planta.json` ausente, ilegível ou inválido |
| `4` | falha ao gravar um arquivo de saída |
| `5` | erro interno inesperado |

`--uma-vez` deve funcionar mesmo quando o mesmo ciclo já foi processado antes.
Nesse caso, a telemetria pode ser reescrita com o mesmo conteúdo, mas **nenhum
comando novo** pode ser emitido.

## 3. Entrada: `planta.json`

Exemplo mínimo aceito:

```json
{
  "versao": 1,
  "sessao": "exemplo-sessao",
  "ciclo": 12,
  "timestamp": "2026-10-21T18:00:00Z",
  "leituras": [
    {"tag": "LT-01", "tipo": "nivel", "valor": 48.5, "unidade": "%", "status": "operando"},
    {"tag": "TT-01", "tipo": "temperatura", "valor": 26.2, "unidade": "C", "status": "operando"}
  ],
  "atuadores": {"bomba": 0.0, "aquecedor": 0.0},
  "ultimo_comando": 0,
  "erro_comando": null,
  "motivo_seguro": "sem_arquivo"
}
```

### 3.1. Regras de validação

- O documento deve ser um objeto JSON. `null`, lista, texto ou objeto vazio são inválidos.
- `versao`: inteiro exatamente `1`. Booleano não é inteiro válido.
- `sessao`: texto não vazio.
- `ciclo`: inteiro positivo e crescente dentro da sessão.
- `timestamp`: texto no formato UTC `AAAA-MM-DDTHH:MM:SSZ`.
- `leituras`: lista não vazia de objetos.
  - `tag`: texto não vazio e único na lista.
  - `tipo`: `nivel` ou `temperatura` na versão 1.
  - `unidade`: `%` para `nivel` e `C` para `temperatura`.
  - `valor`: número finito entre `0` e `100`, ou `null` quando `status` for `falha`.
  - `status`: `operando` ou `falha`.
  - Números não podem ser `NaN`, infinito, booleanos ou textos numéricos.
- `atuadores`: objeto com exatamente `bomba` e `aquecedor`, ambos números finitos
  entre `0` e `100`. Chaves extras, booleanos e textos são inválidos.
- `ultimo_comando`: inteiro não negativo.
- `erro_comando`: texto ou `null`.
- `motivo_seguro`: `sem_arquivo`, `comando_invalido`, `comando_expirado`,
  `sem_comando` ou `null`.
- Campos desconhecidos no envelope podem ser ignorados para compatibilidade.
  Dentro de `leituras`, apenas os campos documentados são usados.

### 3.2. Entrada inválida

Quando a entrada for inválida ou estiver ausente:

- o controlador escreve um diagnóstico no `stderr`;
- retorna código diferente de zero;
- **não sobrescreve** uma `telemetria.json` válida anterior;
- não grava `comando_planta.json` nem altera `controlador_estado.json`.

No modo contínuo, o erro é registrado e a leitura é tentada novamente no próximo
intervalo. No modo `--uma-vez`, o processo encerra com código `3`.

### 3.3. Sessão nova

`(sessao, ciclo)` identifica a aquisição. Quando `sessao` muda, o controlador
descarta o ciclo anterior, zera o comando pendente e reinicia a numeração de ids
a partir do `ultimo_comando` informado pela planta.

## 4. Saída: `telemetria.json`

A telemetria deve conter os campos validados da aquisição e uma lista de alarmes:

```json
{
  "versao": 1,
  "sessao": "exemplo-sessao",
  "ciclo": 12,
  "timestamp": "2026-10-21T18:00:00Z",
  "leituras": [
    {"tag": "LT-01", "tipo": "nivel", "valor": 44.0, "unidade": "%", "status": "operando"},
    {"tag": "TT-01", "tipo": "temperatura", "valor": 23.5, "unidade": "C", "status": "operando"}
  ],
  "atuadores": {"bomba": 0.0, "aquecedor": 0.0},
  "ultimo_comando": 3,
  "erro_comando": null,
  "motivo_seguro": null,
  "alarmes": [
    {
      "codigo": "NIVEL_BAIXO",
      "mensagem": "Nivel abaixo da faixa operacional",
      "severidade": "aviso"
    }
  ]
}
```

Regras:

- Copiar `versao`, `sessao`, `ciclo`, `timestamp`, `leituras`, `atuadores`,
  `ultimo_comando`, `erro_comando` e `motivo_seguro` **sem inventar valores**.
- `atuadores` representa a atuação observada na planta, não a solicitação futura.
- `alarmes` deve existir sempre, mesmo que seja `[]`.
- Cada alarme tem `codigo`, `mensagem` e `severidade` textuais.
- Severidades permitidas: `info`, `aviso`, `critico`.
- A ordem dos alarmes deve ser determinística, seguindo a tabela abaixo.

### 4.1. Alarmes da versão 1

| Código | Condição | Severidade |
|---|---|---|
| `NIVEL_BAIXO` | `LT-01 < 45.0` | `aviso` |
| `NIVEL_ALTO` | `LT-01 > 55.0` | `aviso` |
| `TEMPERATURA_BAIXA` | `TT-01 < 24.0` | `aviso` |
| `TEMPERATURA_ALTA` | `TT-01 > 28.0` | `aviso` |
| `LEITURA_FALHA` | alguma leitura com `status: "falha"` | `critico` |
| `LEITURA_AUSENTE` | falta `LT-01` ou `TT-01` | `critico` |
| `COMANDO_REJEITADO` | `erro_comando` não é `null`, ou `motivo_seguro` é `comando_invalido` ou `comando_expirado` | `aviso` |
| `DADOS_OBSOLETOS` | idade do `timestamp` maior que `--obsolescencia` | `aviso` |

Alarmes são informativos: eles não substituem as leituras nem mudam a atuação
observada. Se a aquisição estiver obsoleta (`DADOS_OBSOLETOS`), a telemetria
ainda pode ser publicada, mas o controlador **não emite comando novo**.

`--obsolescencia 0` desliga a verificação de idade. O limite padrão é 10 segundos
e é diferente do timeout de atuação da planta, que é contado em ciclos.

## 5. Saída: `comando_planta.json`

```json
{
  "versao": 1,
  "sessao": "exemplo-sessao",
  "id": 4,
  "atuadores": {"bomba": 100.0, "aquecedor": 0.0}
}
```

Regras:

- `versao` deve ser o inteiro `1`.
- `sessao` deve ser exatamente a sessão da aquisição validada.
- `id` deve ser inteiro positivo e maior que `ultimo_comando` da planta.
- `atuadores` deve conter exatamente `bomba` e `aquecedor`, com números finitos
  entre `0` e `100`.
- O controlador publica no máximo um comando por aquisição nova.
- Reprocessar o mesmo `(sessao, ciclo)` não pode criar um id novo.
- Para renovar a validade, o controlador publica um comando em toda aquisição
  nova, mesmo que os valores sejam iguais aos anteriores. O id, porém, deve ser
  novo.
- Entrada inválida, leitura ausente, leitura em falha ou dados obsoletos não
  geram comando. A planta aplica seu próprio estado seguro após 5 ciclos sem id
  novo.

### 5.1. Numeração e reconciliação

O estado persistido guarda o último id confirmado e o id pendente. A sequência é:

1. Se `planta.ultimo_comando >= id_pendente`, o comando pendente foi confirmado:
   atualize `ultimo_id_confirmado` e limpe o pendente.
2. Se existe id pendente não confirmado e ainda não expirou, reescreva o **mesmo**
   comando (mesmo id e mesmos atuadores) e não crie id novo.
3. Considere o pendente expirado quando
   `planta.ciclo - ciclo_emissao >= 5`. Nesse caso, limpe o pendente e permita
   um novo comando.
4. Sem pendente, o próximo id é
   `max(planta.ultimo_comando, ultimo_id_confirmado) + 1`.
5. Grave `controlador_estado.json` com o id pendente **antes** de publicar o
   comando. Se a publicação falhar, o estado permite repetir o mesmo id na
   próxima execução.
6. Se o estado estiver ausente ou corrompido, trate como primeira execução:
   use `ultimo_comando` da planta como base e não reaproveite ids antigos.

## 6. Política de controle

A política inicial é histerese simples, sem setpoint contínuo. A interface
`Estrategia` permite trocar a política depois sem alterar a aquisição. O nome
padrão é `histerese`; `--estrategia NOME` escolhe outra política registrada.

| Grandeza | Liga em 100% | Desliga em 0% | Entre os limites |
|---|---|---|---|
| Nível (`LT-01`) | `<= 45.0` | `>= 55.0` | mantém a decisão anterior |
| Temperatura (`TT-01`) | `<= 24.0` | `>= 28.0` | mantém a decisão anterior |

- Estado inicial dos atuadores: `bomba = 0` e `aquecedor = 0`.
- A bomba e o aquecedor trabalham em liga/desliga: apenas `0` ou `100`.
- A histerese evita ligar e desligar a cada ciclo.
- Se faltar `LT-01`, faltar `TT-01` ou alguma leitura estiver em `falha`, a
  política não decide e o controlador não emite comando.
- A decisão é uma sugestão; a planta só confirma a atuação no ciclo seguinte.

### 6.1. Política `proporcional`

Além da histerese, o projeto registra a política `proporcional`. Ela usa alvo e
ganho fixos e satura a saída em `[0, 100]`:

| Grandeza | Alvo | Ganho | Saída |
|---|---|---|---|
| Nível (`LT-01`) | `50.0` | `10.0` | `(50.0 - nivel) * 10.0` |
| Temperatura (`TT-01`) | `26.0` | `20.0` | `(26.0 - temperatura) * 20.0` |

Erro negativo (acima do alvo) produz zero, nunca atuação negativa. A classe
`Proporcional` não guarda estado entre ciclos. Use
`controlador --estrategia proporcional --dados DIR --uma-vez` para selecioná-la;
`proporcional` aparece automaticamente em `--ajuda` por causa do registro.

### 6.2. Pedido do operador

O arquivo `operador_comando.json` contém `versao: 1`, `modo` (`manual` ou
`automatico`) e `atuadores` com exatamente `bomba` e `aquecedor` em `[0, 100]`.
Ausente, o controlador segue no automático. Em `manual`, o pedido substitui a
saída da política somente se a aquisição for válida e não obsoleta. Em
`automatico`, a política registrada volta a decidir. JSON inválido, versão
errada, modo desconhecido ou atuador fora da faixa são ignorados com aviso no
`stderr`, sem derrubar o controle.

## 7. Estado: `controlador_estado.json`

```json
{
  "versao": 1,
  "sessao": "exemplo-sessao",
  "ultimo_ciclo_processado": 12,
  "ultimo_id_confirmado": 3,
  "id_pendente": 4,
  "ciclo_emissao": 12,
  "atuadores_pendentes": {"bomba": 100.0, "aquecedor": 0.0}
}
```

| Campo | Significado |
|---|---|
| `versao` | versão do formato do estado; iniciar em `1` |
| `sessao` | sessão a que o estado pertence |
| `ultimo_ciclo_processado` | último `ciclo` já processado |
| `ultimo_id_confirmado` | maior id que a planta confirmou |
| `id_pendente` | id publicado e ainda não confirmado, ou `null` |
| `ciclo_emissao` | ciclo em que o id pendente foi publicado |
| `atuadores_pendentes` | atuação do id pendente, ou `null` |

Quando não houver pendente, use `id_pendente: null` e
`atuadores_pendentes: null`, com `ciclo_emissao: 0`.

## 8. Escrita atômica e concorrência

- Grave primeiro em um arquivo temporário no mesmo diretório, feche-o e só então
  substitua o destino por renomeação.
- Não escreva diretamente sobre um arquivo que outro processo pode estar lendo.
- No Windows, a renomeação precisa substituir o destino existente
  (`MoveFileExW` com `MOVEFILE_REPLACE_EXISTING` ou equivalente da biblioteca).
  No Linux, `std::filesystem::rename`/`rename` substitui o destino.
- Remova arquivos temporários em caso de erro.
- Não há transação entre vários arquivos. A ordem recomendada é: estado, depois
  comando e telemetria. A planta continua sendo a autoridade sobre a atuação
  realmente aplicada.

## 9. Modo contínuo

- Ler `planta.json`, validar e comparar `(sessao, ciclo)` com o estado.
- Se for o mesmo ciclo, não emitir comando novo; dormir pelo `--intervalo`.
- Se for um ciclo novo, publicar telemetria e, quando a decisão for válida,
  publicar no máximo um comando.
- Se a sessão mudar, reiniciar o acompanhamento de ciclo e ids.
- Em erro transitório de leitura, registrar o diagnóstico e tentar de novo no
  próximo intervalo, sem apagar a última telemetria válida.

## 10. Biblioteca JSON e testes

- Use uma biblioteca JSON para parsing e escape de texto. A escolha do projeto é
  **nlohmann/json** (header-only).
- Coloque o cabeçalho em `controlador/include/nlohmann/json.hpp`. O Makefile já
  inclui `-Icontrolador/include`.
- Não use expressões regulares para analisar JSON.
- Testes C++ da equipe ficam em `tests/cpp/autorais_*.cpp`, com um `main` por
  arquivo. Retorne `0` quando passar e diferente de zero quando falhar.
- A partir da etapa 01, pelo menos um teste C++ autoral é obrigatório.
- Teste casos comuns, fronteiras e falhas. Para cada classe, verifique o
  resultado e o estado preservado após uma recusa.

## 11. Critérios de aceitação por etapa

### Etapa 01 — aquisição e telemetria

- `controlador --dados DIR --uma-vez` retorna `0` para uma aquisição válida.
- `telemetria.json` existe e preserva `versao`, `sessao`, `ciclo`, `timestamp`,
  `leituras`, `atuadores` e `ultimo_comando`.
- `alarmes` existe, mesmo que vazio.
- Entrada inválida retorna código diferente de zero e não sobrescreve a
  telemetria anterior.
- Arquivo ausente retorna código diferente de zero.
- Pelo menos um teste C++ autoral é executado.

### Etapa 02 — comando e confirmação

- O comando tem a mesma sessão da aquisição.
- O `id` é inteiro e maior que `ultimo_comando`.
- Os atuadores são exatamente `bomba` e `aquecedor`, entre `0` e `100`.
- A planta aceita o comando no ciclo seguinte.
- Reprocessar o mesmo ciclo não muda o comando.
- Reiniciar o controlador reconcilia id confirmado e id pendente.

### Etapa 03 — supervisor

- O supervisor lê `telemetria.json`, não `planta.json`.
- A tela mostra tabela de leituras, origem, idade, alarmes e avisos de arquivo
  ausente ou JSON inválido.
- Testes Python autorais cobrem a lógica de leitura e apresentação.

## 12. Estrutura C++

O controlador segue uma organização em **portas e adaptadores**. O núcleo não
inclui nenhum adaptador concreto: ele recebe tudo pronto pela fábrica.

```text
main.cpp              interpreta a CLI
fabrica.cpp           composition root: escolhe adaptadores e política
controlador.cpp       núcleo: lê, decide, reconcilia, publica
   |
   +-- portas.hpp             FonteAquisicao, PublicadorTelemetria,
   |                          PublicadorComando, RepositorioEstado, Relogio
   +-- estrategia.hpp         Estrategia (Strategy) + Histerese + Proporcional
   +-- regras_alarme.hpp      RegraAlarme + AvaliadorAlarmes + catálogo padrão
   +-- gerenciador_comandos   sessão, ciclo, ids, pendência, expiração
   |
   +-- adaptadores
       leitores_arquivo.cpp               FonteAquisicao/FonteSolicitacao -> JSON
       publicadores_arquivo.cpp           PublicadorTelemetria/Comando -> JSON
       repositorio_estado_arquivo.cpp     RepositorioEstado -> JSON
       relogio do sistema                 definido no composition root (fabrica.cpp)
       validacao.cpp / json_util.cpp / tempo.cpp  apoio sem estado
```

| Arquivo | Responsabilidade |
|---|---|
| `contrato.hpp` | constantes do contrato: versão, faixas, timeout, defaults e estratégia padrão |
| `modelo.hpp` | `Leitura`, `Aquisicao`, `Atuadores`, `Comando`, `Alarme`, `EstadoControlador` |
| `portas.hpp` | interfaces pequenas que o núcleo conhece |
| `dependencias.hpp` | agrega as portas que o `Controlador` recebe |
| `estrategia.hpp/.cpp` | `Estrategia` e as políticas `Histerese` e `Proporcional` |
| `regras_alarme.hpp/.cpp` | `RegraAlarme`, o catálogo sequencial e as regras do contrato |
| `gerenciador_comandos.hpp` | porta do protocolo de ids e reconciliação |
| `gerenciador_comandos_padrao.hpp/.cpp` | implementação da versão 1 do protocolo |
| `controlador.hpp/.cpp` | orquestração, códigos de saída e laço contínuo |
| `main.cpp` | interpretar a CLI e chamar o controlador |
| `fabrica.hpp/.cpp` | único lugar que instancia classes concretas |
| `arquivos.hpp/.cpp` | fachada de compatibilidade; delega aos adaptadores |
| `tests/cpp/autorais_*.cpp` | testes dos objetos da equipe |

### 12.1. Onde estender sem apagar código

| Necessidade | O que implementar | Como registrar |
|---|---|---|
| Política nova (PID, manual, tudo desligado) | classe que herda `Estrategia` | `registrar_estrategia("nome", ...)` no próprio `.cpp` |
| Alarme novo | classe que herda `RegraAlarme` | uma linha em `criar_regras_padrao()` |
| Protocolo de ids diferente | classe que herda `GerenciadorComandos` | montagem em `fabrica.cpp` |
| Nova origem de dados | classe que herda `FonteAquisicao` | montagem em `fabrica.cpp` |
| Nova saída (TCP, banco, memória) | `PublicadorTelemetria` ou `PublicadorComando` | montagem em `fabrica.cpp` |
| Outro armazenamento de estado | classe que herda `RepositorioEstado` | montagem em `fabrica.cpp` |
| Tempo controlado em teste | classe que herda `Relogio` | injetar em `Dependencias` |

Exemplo de política nova, em um arquivo próprio:

```cpp
class TudoDesligado : public Estrategia {
public:
    std::optional<Atuadores> decidir(const Aquisicao&) override {
        return Atuadores{};
    }
};

namespace {
[[maybe_unused]] const bool registrada = [] {
    registrar_estrategia("desligado", [] {
        return std::unique_ptr<Estrategia>(new TudoDesligado());
    });
    return true;
}();
}  // namespace
```

Depois disso, `controlador --estrategia desligado --dados dados --uma-vez`
funciona sem alterar `main`, `Controlador`, `fabrica` ou qualquer teste.

O registro estático funciona porque o `Makefile` compila e liga todos os `.cpp`
de `controlador/` diretamente. Se o projeto passar a usar uma biblioteca
estática, o linker pode descartar um objeto não referenciado e o registro
desaparecer; nesse caso, a montagem explícita na fábrica é a alternativa.

### 12.2. Princípios aplicados

- **SRP**: cada classe tem uma razão para mudar e cada arquivo de dados tem um
  único escritor. `Arquivos` foi dividido em leitura, publicação de telemetria,
  publicação de comando, estado e relógio. O `GerenciadorComandos` cuida só do
  protocolo de ids.
- **OCP**: política, regra de alarme, origem, destino e relógio entram como
  novas classes. Nada existente é editado, exceto a linha de registro quando a
  ordem importa (alarmes).
- **LSP**: toda implementação de porta devolve os mesmos tipos e respeita o
  mesmo contrato; `nullopt` continua significando “não foi possível decidir”.
- **ISP**: as portas têm um ou dois métodos. Não existe uma interface “Arquivos”
  gorda obrigando um adaptador de rede a implementar estado.
- **DIP**: `Controlador` depende apenas de `Dependencias` (abstrações). As
  classes concretas aparecem somente em `fabrica.cpp`.

### 12.3. Convenções para manter o código simples

O código deve ser legível para quem está começando. Palavras-chave e recursos
avançados só entram quando resolvem um problema real. Não use por hábito:

| Não use sem necessidade | Use no lugar | Motivo |
|---|---|---|
| `inline` | nada | Só é necessário em funções livres definidas em cabeçalhos. Neste projeto não há nenhuma. |
| `constexpr` | `const` | `const` já garante que o valor não muda; `constexpr` só é útil para cálculo em tempo de compilação. |
| `explicit` | construtor normal | O projeto não faz conversões implícitas de texto para objetos. |
| `final` | classe normal | Não precisamos impedir herança. |
| `operator==` / `operator!=` | comparar os campos diretamente | Crie operadores apenas quando realmente forem usados. |

Regras que continuam valendo:

- `const` em valores fixos do contrato.
- `virtual`, `override` e destrutor virtual (`= default`) são mantidos porque
  as portas e o padrão **Strategy** dependem deles; `override` também faz o
  compilador avisar se a assinatura estiver errada.
- `#pragma once` é o include guard padrão dos cabeçalhos.
- `std::optional` representa campos que aceitam `null` no JSON e “sem decisão”.
- `std::unique_ptr` expressa posse; `std::move` é usado somente para transferir
  essa posse (por exemplo, `Dependencias` e a lista de regras).
- `namespace { ... }` é usado para funções auxiliares locais de um `.cpp`, para
  não colidir com outro arquivo. Não é proteção contra o `main`.
- Prefira nomes curtos e diretos (`Estrategia`, `Histerese`, `Relogio`).

## 13. Extensões compatíveis

- Comandos de operador pelo supervisor usam `operador_comando.json`, validação
  e decisão final do controlador. O supervisor não escreve diretamente em
  `comando_planta.json`.
- O supervisor pode manter `historico.db` (SQLite) com escrita exclusiva sua.
  Cada aquisição é deduplicada por `(sessao, ciclo)` e pode ser exportada em CSV.
  O banco é derivado de `telemetria.json`; apagá-lo não afeta o controle.
- TCP é opcional; a execução por arquivos deve continuar funcionando.
- Mudanças de tags, unidades, faixas, alarmes ou política exigem atualização
  deste contrato, dos fixtures e dos testes afetados.
- Preserve a possibilidade de executar a planta original com a configuração
  padrão para manter as regressões.
