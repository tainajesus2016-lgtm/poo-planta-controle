"""Casos autorais do arquivo de pedido de atuação do operador."""

import json
from pathlib import Path
import tempfile
import unittest

from supervisor.operacao import (
    NOME_OPERADOR,
    carregar_solicitacao,
    salvar_solicitacao,
    validar_solicitacao,
)


class TestOperacao(unittest.TestCase):
    def setUp(self):
        self.temporario = tempfile.TemporaryDirectory()
        self.pasta = Path(self.temporario.name)

    def tearDown(self):
        self.temporario.cleanup()

    def test_salvar_e_carregar_pedido_manual(self):
        salvar_solicitacao(self.pasta, "manual", 33.0, 44.0)

        solicitacao, erro = carregar_solicitacao(self.pasta)

        self.assertIsNone(erro)
        self.assertEqual(solicitacao["modo"], "manual")
        self.assertEqual(solicitacao["atuadores"], {"bomba": 33.0, "aquecedor": 44.0})
        self.assertEqual(
            json.loads((self.pasta / NOME_OPERADOR).read_text(encoding="utf-8")),
            {
                "versao": 1,
                "modo": "manual",
                "atuadores": {"bomba": 33.0, "aquecedor": 44.0},
            },
        )
        self.assertEqual(list(self.pasta.glob("*.tmp")), [])

    def test_arquivo_ausente_nao_e_erro(self):
        solicitacao, erro = carregar_solicitacao(self.pasta)

        self.assertIsNone(solicitacao)
        self.assertIsNone(erro)

    def test_json_invalido_devolve_mensagem(self):
        (self.pasta / NOME_OPERADOR).write_text("{", encoding="utf-8")

        solicitacao, erro = carregar_solicitacao(self.pasta)

        self.assertIsNone(solicitacao)
        self.assertIn("inválido", erro)

    def test_documento_fora_do_contrato_devolve_mensagem(self):
        casos = [
            [],
            {"versao": 2, "modo": "manual", "atuadores": {"bomba": 0, "aquecedor": 0}},
            {"versao": 1, "modo": "outro", "atuadores": {"bomba": 0, "aquecedor": 0}},
            {"versao": 1, "modo": "manual", "atuadores": {"bomba": 0}},
            {"versao": 1, "modo": "manual", "atuadores": {"bomba": 101, "aquecedor": 0}},
            {"versao": 1, "modo": "manual", "atuadores": {"bomba": True, "aquecedor": 0}},
        ]
        for documento in casos:
            with self.subTest(documento=documento):
                with self.assertRaises(ValueError):
                    validar_solicitacao(documento)

    def test_salvar_recusa_valores_invalidos_sem_criar_arquivo(self):
        with self.assertRaises(ValueError):
            salvar_solicitacao(self.pasta, "manual", -1, 50)

        self.assertFalse((self.pasta / NOME_OPERADOR).exists())


if __name__ == "__main__":
    unittest.main()
