"""Casos autorais do histórico SQLite e da exportação CSV."""

import csv
import io
from pathlib import Path
import tempfile
import unittest

from supervisor.historico import (
    carregar_historico,
    contar_amostras,
    exportar_csv,
    registrar_telemetria,
)


def telemetria(ciclo, nivel=50.0, temperatura=25.0, sessao="sessao-historico"):
    return {
        "versao": 1,
        "sessao": sessao,
        "ciclo": ciclo,
        "timestamp": "2026-10-21T18:00:00Z",
        "leituras": [
            {"tag": "LT-01", "tipo": "nivel", "valor": nivel,
             "unidade": "%", "status": "operando"},
            {"tag": "TT-01", "tipo": "temperatura", "valor": temperatura,
             "unidade": "C", "status": "operando"},
        ],
        "atuadores": {"bomba": 0.0, "aquecedor": 0.0},
        "alarmes": [],
    }


class TestHistorico(unittest.TestCase):
    def setUp(self):
        self.temporario = tempfile.TemporaryDirectory()
        self.pasta = Path(self.temporario.name)
        self.banco = self.pasta / "sub" / "historico.db"

    def tearDown(self):
        self.temporario.cleanup()

    def test_grava_e_deduplica_por_sessao_e_ciclo(self):
        self.assertTrue(registrar_telemetria(self.banco, telemetria(1)))
        self.assertFalse(registrar_telemetria(self.banco, telemetria(1)))

        self.assertEqual(contar_amostras(self.banco), 1)
        historico = carregar_historico(self.banco)
        self.assertEqual(len(historico), 1)
        self.assertEqual(historico[0]["valores"]["LT-01"], 50.0)

    def test_preserva_ordem_e_limite(self):
        for ciclo in range(1, 5):
            registrar_telemetria(self.banco, telemetria(ciclo, nivel=50 + ciclo))

        historico = carregar_historico(self.banco, limite=2)

        self.assertEqual([amostra["ciclo"] for amostra in historico], [3, 4])
        self.assertEqual(historico[-1]["valores"]["LT-01"], 54.0)

    def test_filtra_por_sessao_sem_misturar_ciclos(self):
        registrar_telemetria(self.banco, telemetria(1, sessao="sessao-a"))
        registrar_telemetria(self.banco, telemetria(1, sessao="sessao-b"))
        registrar_telemetria(self.banco, telemetria(2, sessao="sessao-a"))

        historico = carregar_historico(self.banco, sessao="sessao-a")

        self.assertEqual(
            [(amostra["sessao"], amostra["ciclo"]) for amostra in historico],
            [("sessao-a", 1), ("sessao-a", 2)],
        )
        self.assertEqual(contar_amostras(self.banco), 3)

    def test_ignora_telemetria_invalida(self):
        self.assertFalse(registrar_telemetria(self.banco, "texto"))
        self.assertFalse(registrar_telemetria(self.banco, {"sessao": "x"}))
        self.assertFalse(
            registrar_telemetria(self.banco, {"sessao": "", "ciclo": 1})
        )

        self.assertEqual(contar_amostras(self.banco), 0)

    def test_leitura_sem_valor_fica_fora_do_grafico_mas_aparece_no_csv(self):
        documento = telemetria(1)
        documento["leituras"][0]["valor"] = None
        documento["leituras"][0]["status"] = "falha"
        registrar_telemetria(self.banco, documento)

        historico = carregar_historico(self.banco)
        self.assertNotIn("LT-01", historico[0]["valores"])
        self.assertEqual(historico[0]["valores"]["TT-01"], 25.0)

        linhas = list(csv.DictReader(io.StringIO(exportar_csv(self.banco))))
        falha = [linha for linha in linhas if linha["tag"] == "LT-01"]
        self.assertEqual(len(falha), 1)
        self.assertEqual(falha[0]["valor"], "")
        self.assertEqual(falha[0]["status"], "falha")

    def test_exporta_csv_com_cabecalho_e_valores(self):
        registrar_telemetria(self.banco, telemetria(1, nivel=63.25))

        texto = exportar_csv(self.banco)
        linhas = list(csv.DictReader(io.StringIO(texto)))

        self.assertTrue(texto.startswith("sessao,ciclo,timestamp,tag"))
        self.assertEqual(len(linhas), 2)
        nivel = [linha for linha in linhas if linha["tag"] == "LT-01"][0]
        self.assertEqual(nivel["sessao"], "sessao-historico")
        self.assertEqual(nivel["ciclo"], "1")
        self.assertEqual(float(nivel["valor"]), 63.25)
        self.assertEqual(nivel["unidade"], "%")

    def test_csv_vazio_tem_somente_cabecalho(self):
        texto = exportar_csv(self.banco)

        self.assertEqual(texto.count("\n"), 1)
        self.assertIn("status", texto.splitlines()[0])


if __name__ == "__main__":
    unittest.main()
