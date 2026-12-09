"""Histórico persistente do supervisor em SQLite e exportação CSV.

O supervisor é o único escritor de ``historico.db``. Cada aquisição é gravada
uma única vez, usando ``(sessao, ciclo)`` como chave; leituras sem valor
numérico (por exemplo, falha) são preservadas com valor vazio.
"""

import csv
import io
import math
from pathlib import Path
import sqlite3


NOME_BANCO = "historico.db"
LIMITE_PADRAO = 500

# Erros que a tela deve tratar sem derrubar o painel.
ErroHistorico = (sqlite3.Error, OSError, ValueError)

_ESQUEMA = """
CREATE TABLE IF NOT EXISTS amostras (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    sessao TEXT NOT NULL,
    ciclo INTEGER NOT NULL,
    timestamp TEXT,
    UNIQUE (sessao, ciclo)
);

CREATE TABLE IF NOT EXISTS leituras (
    amostra_id INTEGER NOT NULL REFERENCES amostras(id) ON DELETE CASCADE,
    tag TEXT NOT NULL,
    tipo TEXT,
    valor REAL,
    unidade TEXT,
    status TEXT,
    PRIMARY KEY (amostra_id, tag)
);

CREATE INDEX IF NOT EXISTS idx_amostras_sessao_ciclo
    ON amostras (sessao, ciclo);
"""


def _numero(valor):
    return type(valor) in (int, float) and math.isfinite(valor)


def _conectar(caminho):
    caminho = Path(caminho)
    caminho.parent.mkdir(parents=True, exist_ok=True)
    conexao = sqlite3.connect(caminho, timeout=5)
    conexao.execute("PRAGMA foreign_keys = ON")
    conexao.execute("PRAGMA busy_timeout = 5000")
    conexao.executescript(_ESQUEMA)
    return conexao


def registrar_telemetria(caminho, telemetria):
    """Grava uma aquisição no banco; devolve ``True`` se ela era nova."""
    if not isinstance(telemetria, dict):
        return False

    sessao = telemetria.get("sessao")
    ciclo = telemetria.get("ciclo")
    if not isinstance(sessao, str) or not sessao or type(ciclo) is not int:
        return False

    timestamp = telemetria.get("timestamp")
    if not isinstance(timestamp, str):
        timestamp = None

    conexao = _conectar(caminho)
    try:
        with conexao:
            cursor = conexao.execute(
                "INSERT OR IGNORE INTO amostras (sessao, ciclo, timestamp) "
                "VALUES (?, ?, ?)",
                (sessao, ciclo, timestamp),
            )
            if cursor.rowcount == 0:
                return False

            amostra_id = cursor.lastrowid
            leituras = telemetria.get("leituras")
            if not isinstance(leituras, list):
                leituras = []

            for leitura in leituras:
                if not isinstance(leitura, dict):
                    continue
                tag = leitura.get("tag")
                if not isinstance(tag, str) or not tag:
                    continue
                valor = leitura.get("valor")
                valor = valor if _numero(valor) else None
                conexao.execute(
                    "INSERT OR IGNORE INTO leituras "
                    "(amostra_id, tag, tipo, valor, unidade, status) "
                    "VALUES (?, ?, ?, ?, ?, ?)",
                    (
                        amostra_id,
                        tag,
                        leitura.get("tipo"),
                        valor,
                        leitura.get("unidade"),
                        leitura.get("status"),
                    ),
                )
        return True
    finally:
        conexao.close()


def contar_amostras(caminho):
    """Devolve quantas aquisições já estão persistidas."""
    conexao = _conectar(caminho)
    try:
        linha = conexao.execute("SELECT COUNT(*) FROM amostras").fetchone()
        return int(linha[0]) if linha else 0
    finally:
        conexao.close()


def carregar_historico(caminho, limite=LIMITE_PADRAO, sessao=None):
    """Devolve as últimas amostras no mesmo formato do histórico em memória.

    Quando ``sessao`` é informada, o gráfico não mistura ciclos de sessões
    diferentes; a exportação CSV continua trazendo o banco completo.
    """
    if type(limite) is not int or limite <= 0:
        limite = LIMITE_PADRAO

    conexao = _conectar(caminho)
    try:
        if isinstance(sessao, str) and sessao:
            amostras = conexao.execute(
                "SELECT id, sessao, ciclo, timestamp FROM amostras "
                "WHERE sessao = ? ORDER BY id DESC LIMIT ?",
                (sessao, limite),
            ).fetchall()
        else:
            amostras = conexao.execute(
                "SELECT id, sessao, ciclo, timestamp FROM amostras "
                "ORDER BY id DESC LIMIT ?",
                (limite,),
            ).fetchall()

        historico = []
        for amostra_id, sessao, ciclo, timestamp in reversed(amostras):
            valores = {}
            for tag, valor in conexao.execute(
                "SELECT tag, valor FROM leituras "
                "WHERE amostra_id = ? ORDER BY tag",
                (amostra_id,),
            ):
                if _numero(valor):
                    valores[tag] = valor
            historico.append(
                {
                    "sessao": sessao,
                    "ciclo": ciclo,
                    "timestamp": timestamp,
                    "valores": valores,
                }
            )
        return historico
    finally:
        conexao.close()


def exportar_csv(caminho):
    """Exporta o histórico em formato longo, uma linha por leitura."""
    conexao = _conectar(caminho)
    try:
        linhas = conexao.execute(
            "SELECT a.sessao, a.ciclo, a.timestamp, l.tag, l.tipo, "
            "l.valor, l.unidade, l.status "
            "FROM amostras AS a "
            "LEFT JOIN leituras AS l ON l.amostra_id = a.id "
            "ORDER BY a.id, l.tag"
        ).fetchall()
    finally:
        conexao.close()

    saida = io.StringIO(newline="")
    escritor = csv.writer(saida, lineterminator="\n")
    escritor.writerow(
        ["sessao", "ciclo", "timestamp", "tag", "tipo", "valor", "unidade", "status"]
    )
    escritor.writerows(linhas)
    return saida.getvalue()
