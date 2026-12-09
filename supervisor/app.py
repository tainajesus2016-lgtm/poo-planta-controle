"""Painel de supervisão; lê a telemetria e publica pedidos do operador.

O controlador continua sendo o único escritor de ``comando_planta.json``. O
painel grava apenas ``operador_comando.json`` e o histórico SQLite.
"""

import os
import sys
from pathlib import Path

import streamlit as st

# Permite importar "supervisor.telemetria" ao rodar como script.
RAIZ = Path(__file__).resolve().parents[1]
if str(RAIZ) not in sys.path:
    sys.path.insert(0, str(RAIZ))

from supervisor.historico import (
    ErroHistorico,
    NOME_BANCO,
    carregar_historico,
    contar_amostras,
    exportar_csv,
    registrar_telemetria,
)
from supervisor.operacao import carregar_solicitacao, salvar_solicitacao
from supervisor.telemetria import (
    LIMITE_HISTORICO_PADRAO,
    atualizar_historico,
    calcular_idade,
    carregar_telemetria,
    montar_alarmes,
    montar_grafico,
    montar_linhas,
    montar_series,
)

# Limite de obsolescência da tela, independente do timeout de atuação da planta
# (contado em ciclos). Acima deste valor a aquisição é destacada como antiga,
# mas continua legível para diagnóstico.
LIMITE_OBSOLESCENCIA_S = 10.0

# A tela relê a telemetria do controlador; não há broker. O banco local guarda
# apenas o histórico derivado, nunca decisões de controle.
INTERVALO_ATUALIZACAO_S = 2


def formatar_idade(idade):
    if idade is None:
        return "desconhecida"
    if idade < 0:
        return f"{idade:.1f} s (futuro)"
    return f"{idade:.1f} s"


def mostrar_alarmes(alarmes):
    st.subheader("Alertas")
    if not alarmes:
        st.success("Nenhum alarme ativo.")
        return

    # Cards coloridos: crítico em vermelho, aviso em amarelo e informação em azul.
    for alarme in alarmes:
        codigo = alarme["Código"] or "ALARME"
        mensagem = alarme["Mensagem"] or "Sem descrição"
        severidade = alarme["Severidade"] or "info"
        texto = f"{codigo}: {mensagem}"
        if severidade == "critico":
            st.error(texto)
        elif severidade == "aviso":
            st.warning(texto)
        else:
            st.info(texto)

    with st.expander("Detalhes dos alarmes"):
        st.dataframe(alarmes, use_container_width=True)


def _atuador(valor):
    if type(valor) in (int, float) and 0 <= valor <= 100:
        return float(valor)
    return 0.0


def mostrar_atuacao(dados, telemetria):
    st.subheader("Atuação da planta")
    atuadores = telemetria.get("atuadores")
    if isinstance(atuadores, dict):
        colunas = st.columns(2)
        with colunas[0]:
            st.metric("Bomba (observada)", f"{_atuador(atuadores.get('bomba')):.1f}%")
        with colunas[1]:
            st.metric(
                "Aquecedor (observado)",
                f"{_atuador(atuadores.get('aquecedor')):.1f}%",
            )
    else:
        st.warning("A telemetria não possui o bloco de atuadores.")

    solicitacao, erro = carregar_solicitacao(dados)
    if erro:
        st.warning(erro)

    modo = solicitacao["modo"] if solicitacao else "automatico"
    st.caption(
        f"Modo solicitado: {modo}. O controlador valida o pedido e continua "
        "sendo o único escritor de comando_planta.json."
    )

    atuais = solicitacao["atuadores"] if solicitacao else {}
    with st.expander("Pedido de atuação"):
        manual = st.toggle("Modo manual", value=modo == "manual")
        bomba = st.slider(
            "Bomba (%)",
            min_value=0.0,
            max_value=100.0,
            value=_atuador(atuais.get("bomba")),
            step=1.0,
        )
        aquecedor = st.slider(
            "Aquecedor (%)",
            min_value=0.0,
            max_value=100.0,
            value=_atuador(atuais.get("aquecedor")),
            step=1.0,
        )
        if st.button("Aplicar pedido"):
            try:
                salvar_solicitacao(
                    dados,
                    "manual" if manual else "automatico",
                    bomba,
                    aquecedor,
                )
            except (OSError, ValueError) as falha:
                st.error(f"Não foi possível gravar o pedido: {falha}")
            else:
                st.success(
                    "Pedido publicado. Ele será aplicado quando o controlador "
                    "processar a próxima aquisição válida."
                )


@st.fragment(run_every=INTERVALO_ATUALIZACAO_S)
def painel(dados):
    caminho = dados / "telemetria.json"
    st.caption(
        f"Ingestão: {caminho} (somente telemetria.json) · "
        f"atualização automática a cada {INTERVALO_ATUALIZACAO_S} s"
    )

    telemetria, erro = carregar_telemetria(dados)
    if erro:
        st.warning(erro)
        return

    sessao = telemetria.get("sessao", "desconhecida")
    ciclo = telemetria.get("ciclo", "desconhecido")
    timestamp = telemetria.get("timestamp")
    idade = calcular_idade(timestamp)
    linhas = montar_linhas(telemetria)
    grafico = montar_grafico(telemetria)
    alarmes = montar_alarmes(telemetria)

    caminho_banco = dados / NOME_BANCO
    erro_historico = None
    try:
        registrar_telemetria(caminho_banco, telemetria)
        total_persistido = contar_amostras(caminho_banco)
        historico = carregar_historico(
            caminho_banco,
            LIMITE_HISTORICO_PADRAO,
            sessao=telemetria.get("sessao"),
        )
    except ErroHistorico as falha:
        erro_historico = str(falha)
        total_persistido = 0
        historico = atualizar_historico(
            st.session_state.get("historico", []),
            telemetria,
        )
    st.session_state["historico"] = historico

    st.subheader("Estado atual")
    colunas = st.columns(4)
    with colunas[0]:
        st.metric("Ciclo", ciclo)
    with colunas[1]:
        st.metric("Idade da aquisição", formatar_idade(idade))
    with colunas[2]:
        st.metric("Leituras", len(linhas))
    with colunas[3]:
        st.metric("Alertas ativos", len(alarmes))

    st.caption(
        f"Sessão: {sessao} | Aquisição: {timestamp or 'desconhecida'} | "
        f"Amostras no SQLite: {total_persistido}"
    )
    if erro_historico:
        st.warning(
            "Histórico persistente indisponível; usando memória da sessão: "
            f"{erro_historico}"
        )

    if idade is not None and idade > LIMITE_OBSOLESCENCIA_S:
        st.warning(
            "Telemetria antiga: a última aquisição tem mais de "
            f"{LIMITE_OBSOLESCENCIA_S:.0f} s. Os valores abaixo não são uma "
            "medição nova."
        )

    if linhas:
        st.dataframe(linhas, use_container_width=True)
        if grafico:
            st.subheader("Leituras atuais")
            st.bar_chart(grafico, x="Tag", y="Valor")
            st.caption("Cada tag usa a unidade indicada na tabela de leituras.")
    else:
        st.warning("Telemetria sem leituras.")

    mostrar_atuacao(dados, telemetria)

    series, tags = montar_series(historico)
    st.subheader("Histórico persistente")
    if tags and len(series) >= 2:
        st.line_chart(series, x="Ciclo", y=tags)
        st.caption(
            f"{len(series)} aquisições no SQLite. O histórico sobrevive ao "
            "recarregamento da página e deduplica por sessão/ciclo."
        )
    elif tags:
        st.info(
            "Aguardando novas aquisições para desenhar o histórico. "
            "O gráfico cresce a cada ciclo novo gravado no SQLite."
        )
    else:
        st.info("O histórico ainda não possui leituras numéricas.")

    try:
        csv_historico = exportar_csv(caminho_banco)
    except ErroHistorico as falha:
        csv_historico = None
        st.warning(f"Não foi possível preparar o CSV: {falha}")
    if csv_historico is not None:
        st.download_button(
            "Exportar histórico em CSV",
            data=csv_historico,
            file_name="historico.csv",
            mime="text/csv",
        )

    mostrar_alarmes(alarmes)


def main():
    dados = Path(os.environ.get("POO_DADOS", "dados"))
    st.title("Supervisório da planta didática")
    painel(dados)


if __name__ == "__main__":
    main()
