"""Regression cases for incremental production source review."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import audit_production as policy
sys.path.pop(0)


def source(text, path="indra/newview/example.cpp"):
    return Path(path), text, set(range(1, len(text.splitlines()) + 1))


class ProductionPolicyTests(unittest.TestCase):
    def test_constant_branches(self):
        for condition in ("#if 0 // parked", "# if (false)", "#elif 1", "if (false)",
                          "if constexpr (true)", "if (\n /* off */ (0))", "#if \\\n0"):
            with self.subTest(condition=condition):
                self.assertEqual(len(policy.audit([source(condition)])), 1)

    def test_live_conditions_and_noncode(self):
        text = """
        // #if 0
        /* if(false) */
        const char* message = R"doc(
        #if 0
        if (false)
        )doc";
        if ((true) == enabled) run();
        if (enabled && valid) run();
        if constexpr (Type::available) run();
        #if (0) || OTHER
        #if LL_DARWIN
        do { run(); } while (0);
        bool pending = false;
        """
        self.assertEqual(policy.audit([source(text)]), [])

    def test_dormant_switches_and_same_value_reset(self):
        text = """
        bool gAvatarBacklight = false;
        bool LLViewerTexture::sFreezeImageUpdates = false;
        LLViewerTexture::sFreezeImageUpdates = false;
        bool LLVOAvatar::sShowAttachmentPoints = false;
        constexpr bool USE_MIPMAPS = false;
        """
        self.assertEqual(len(policy.audit([source(text)])), 4)

    def test_controls_and_safety_constraints(self):
        declarations = """
        bool LLFontGL::sEnableShaderShadow = true;
        // Controlled by the preferences listener in settings.cpp
        bool sShowNames = false;
        // Fixed policy avoids a query on bounds in a different coordinate space
        constexpr bool USE_INNER_QUERIES = false;
        """
        writer = "LLFontGL::sEnableShaderShadow = settings.getBOOL(key);"
        self.assertEqual(policy.audit([source(declarations), source(writer, "indra/newview/settings.cpp")]), [])
        self.assertEqual(len(policy.audit([source(declarations), source("// " + writer)])), 1)

    def test_git_diff_includes_commits_index_and_working_tree(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            def git(*args):
                subprocess.run(["git", "-c", "user.name=Test", "-c", "user.email=test@example.invalid",
                                "-c", "commit.gpgsign=false", *args], cwd=root, check=True, capture_output=True)
            git("init", "-q")
            path = root / "indra/old file.cpp"
            path.parent.mkdir()
            path.write_text("#if 0\n#endif\nint value;\n")
            git("add", ".")
            git("commit", "-qm", "base")
            path.write_text(path.read_text() + "if (false) old();\n")
            git("commit", "-qam", "branch")
            for name in ("shader.metal", "tests/mock.cpp", "vendor/foreign.cpp"):
                new = path.parent / name
                new.parent.mkdir(exist_ok=True)
                new.write_text("#if 0\n#endif\n")
            git("add", ".")
            path.write_text(path.read_text() + "bool sShowExtra = false;\n")
            issues = policy.audit(policy.changed_sources(root, "HEAD^"))
            self.assertEqual(len(issues), 3, issues)
            self.assertIn("old file.cpp:4", issues[0])
            self.assertIn("shader.metal:1", issues[1])
            self.assertIn("sShowExtra", issues[2])
            with self.assertRaises(subprocess.CalledProcessError):
                list(policy.changed_sources(root, "missing-base"))
