"""Pedido de atuação feito pelo operador no supervisor.

O supervisor grava somente ``operador_comando.json``. O controlador é o único
que lê esse arquivo e publica ``comando_planta.json``; assim o contrato de um
único escritor por arquivo continua válido.
"""

import json
import math
import os
from pathlib import Path
import tempfile


NOME_OPERADOR = "operador_comando.json"
MODOS = ("manual", "automatico")


def _numero(valor):
    """Aceita números finitos, recusando bool e textos numéricos."""
    return type(valor) in (int, float) and math.isfinite(valor)


def validar_solicitacao(documento):
    """Valida o documento e devolve uma cópia normalizada.

    Lança ``ValueError`` quando o formato não segue o contrato do operador.
    """
    if not isinstance(documento, dict):
        raise ValueError("pedido do operador deve ser um objeto JSON")

    if type(documento.get("versao")) is not int or documento["versao"] != 1:
        raise ValueError("versao do pedido deve ser 1")

    modo = documento.get("modo")
    if modo not in MODOS:
        raise ValueError("modo do pedido deve ser manual ou automatico")

    atuadores = documento.get("atuadores")
    if not isinstance(atuadores, dict) or set(atuadores) != {
        "bomba",
        "aquecedor",
    }:
        raise ValueError("atuadores deve conter somente bomba e aquecedor")

    for nome, valor in atuadores.items():
        if not _numero(valor) or not 0 <= valor <= 100:
            raise ValueError(
                f"atuador {nome} deve ser numero finito entre 0 e 100"
            )

    return {
        "versao": 1,
        "modo": modo,
        "atuadores": {
            "bomba": atuadores["bomba"],
            "aquecedor": atuadores["aquecedor"],
        },
    }


def carregar_solicitacao(pasta):
    """Lê ``<pasta>/operador_comando.json``.

    Devolve ``(documento, None)`` quando válido, ``(None, None)`` quando o
    arquivo não existe e ``(None, mensagem)`` quando está inválido. A tela não
    deve quebrar por causa de um arquivo de operador malformado.
    """
    caminho = Path(pasta) / NOME_OPERADOR
    try:
        with caminho.open(encoding="utf-8") as arquivo:
            documento = json.load(arquivo)
    except FileNotFoundError:
        return None, None
    except json.JSONDecodeError as erro:
        return None, f"Pedido do operador inválido em {caminho}: {erro.msg}."
    except (OSError, UnicodeError) as erro:
        return None, f"Não foi possível ler {caminho}: {erro}"

    try:
        return validar_solicitacao(documento), None
    except ValueError as erro:
        return None, f"Pedido do operador recusado em {caminho}: {erro}."


def salvar_solicitacao(pasta, modo, bomba, aquecedor):
    """Publica o pedido de forma atômica e devolve o documento gravado."""
    documento = validar_solicitacao(
        {
            "versao": 1,
            "modo": modo,
            "atuadores": {"bomba": bomba, "aquecedor": aquecedor},
        }
    )

    destino = Path(pasta) / NOME_OPERADOR
    destino.parent.mkdir(parents=True, exist_ok=True)
    temporario = None
    try:
        with tempfile.NamedTemporaryFile(
            mode="w",
            encoding="utf-8",
            dir=destino.parent,
            prefix=f".{destino.name}.",
            suffix=".tmp",
            delete=False,
        ) as arquivo:
            temporario = Path(arquivo.name)
            json.dump(documento, arquivo, ensure_ascii=False, allow_nan=False)
            arquivo.write("\n")
        os.replace(temporario, destino)
    finally:
        if temporario is not None:
            temporario.unlink(missing_ok=True)

    return documento
