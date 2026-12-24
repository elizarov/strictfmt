from __future__ import annotations

import io
import os
import re
import runpy
import shutil
import subprocess
import sys
import tempfile
import unittest
from contextlib import contextmanager, redirect_stderr
from dataclasses import dataclass
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from cli_test_utils import run_text_command


TEST_ROOT = Path(__file__).resolve().parent
STRICTFMT_ROOT = Path(os.environ.get("STRICTFMT_PROJECT_ROOT", TEST_ROOT.parents[1])).resolve()
TEST_TEMP_ROOT = Path(os.environ.get("STRICTFMT_TEST_TEMP_ROOT", STRICTFMT_ROOT / "build")).resolve()
FORMAT_EXE = Path(os.environ.get("STRICTFMT_EXE", STRICTFMT_ROOT / "build" / "strictfmt.exe")).resolve()
FORMAT_EXE_ARGS = os.environ.get("STRICTFMT_EXE_ARGS", "").split()
EXPECTED_VERSION = os.environ.get("STRICTFMT_EXPECTED_VERSION")
PLATFORM_LINE_ENDING = os.linesep.encode("ascii")
PRETTY_PRINTER_SOURCE = STRICTFMT_ROOT / "src" / "format" / "impl" / "format_pretty_printer.cpp"
GRAMMAR_REGENERATOR = STRICTFMT_ROOT / "tools" / "regenerate_tree_sitter_grammar.py"
EXTERNAL_ROOT = STRICTFMT_ROOT / "external"
DOCS_ROOT = STRICTFMT_ROOT / "docs"
DOCUMENTATION_CONFIG_START = "<!-- .cpp-format"
DOCUMENTATION_CONFIG_END = "-->"
DOCUMENTATION_CPP_LANGUAGES = frozenset(
    ("c", "c++", "cc", "cpp", "cxx", "h", "h++", "hh", "hpp", "hxx")
)
MARKDOWN_FENCE_PATTERN = re.compile(r"^(?P<fence>`{3,}|~{3,})(?P<info>.*)$")
SOURCE_SUFFIXES = {
    ".c",
    ".cc",
    ".cpp",
    ".cxx",
    ".c++",
    ".h",
    ".hh",
    ".hpp",
    ".hxx",
    ".h++",
    ".ipp",
    ".inl",
    ".tpp",
}
INPUT_FIXTURE = Path("src") / "format_test_input.cpp"
OUTPUT_FIXTURE = Path("src") / "format_test_output.cpp"
CONTROL_COMMENTS_INPUT_FIXTURE = Path("src") / "format_control_comments_input.cpp"
CONTROL_COMMENTS_OUTPUT_FIXTURE = Path("src") / "format_control_comments_output.cpp"
NESTED_TEMPLATE_CALLS_INPUT_FIXTURE = Path("src") / "format_nested_template_calls_input.cpp"
NESTED_TEMPLATE_CALLS_OUTPUT_FIXTURE = Path("src") / "format_nested_template_calls_output.cpp"
PREPROCESSOR_EOF_INPUT_FIXTURE = Path("src") / "format_preprocessor_eof_input.cpp"
PREPROCESSOR_EOF_OUTPUT_FIXTURE = Path("src") / "format_preprocessor_eof_output.cpp"
MACROS_INPUT_FIXTURE = Path("src") / "format_macros_input.cpp"
MACROS_OUTPUT_FIXTURE = Path("src") / "format_macros_output.cpp"
UNCONFIGURED_MACROS_INPUT_FIXTURE = Path("src") / "format_unconfigured_macros_input.cpp"
UNCONFIGURED_MACROS_OUTPUT_FIXTURE = Path("src") / "format_unconfigured_macros_output.cpp"
MAIN_INCLUDE_INPUT_FIXTURE = Path("src") / "format_main_include_input.cpp"
MAIN_INCLUDE_OUTPUT_FIXTURE = Path("src") / "format_main_include_output.cpp"
OPTIMIZATION_INPUT_FIXTURE = Path("src") / "format_optimization_input.cpp"
OPTIMIZATION_OUTPUT_FIXTURE = Path("src") / "format_optimization_output.cpp"
CHAIN_INPUT_FIXTURE = Path("src") / "format_chain_input.cpp"
CHAIN_OUTPUT_FIXTURE = Path("src") / "format_chain_output.cpp"
DSL_INPUT_FIXTURE = Path("src") / "format_dsl_input.cpp"
DSL_OUTPUT_FIXTURE = Path("src") / "format_dsl_output.cpp"
CONTINUATIONS_INPUT_FIXTURE = Path("src") / "format_continuations_input.cpp"
CONTINUATIONS_OUTPUT_FIXTURE = Path("src") / "format_continuations_output.cpp"
FORCED_SEPARATORS_INPUT_FIXTURE = Path("src") / "format_forced_separators_input.cpp"
FORCED_SEPARATORS_OUTPUT_FIXTURE = Path("src") / "format_forced_separators_output.cpp"
NON_ASCII_INPUT_FIXTURE = Path("src") / "format_non_ascii_input.cpp"
NON_ASCII_OUTPUT_FIXTURE = Path("src") / "format_non_ascii_output.cpp"
USERVER_INPUT_FIXTURE = Path("src") / "format_userver_input.cpp"
USERVER_OUTPUT_FIXTURE = Path("src") / "format_userver_output.cpp"
IFDEF_INPUT_FIXTURE = Path("src") / "format_ifdef_input.cpp"
IFDEF_OUTPUT_FIXTURE = Path("src") / "format_ifdef_output.cpp"
UNSUPPORTED_INPUT_FIXTURE = Path("src") / "format_unsupported_input.cpp"
UNSUPPORTED_OUTPUT_FIXTURE = Path("src") / "format_unsupported_output.cpp"
UNSUPPORTED_WARNINGS_FIXTURE = Path("src") / "format_unsupported_output.txt"
CONDITIONAL_SCOPE_ERROR_INPUT_FIXTURE = Path("src") / "format_conditional_scope_error_input.cpp"
CONDITIONAL_SCOPE_ERROR_OUTPUT_FIXTURE = Path("src") / "format_conditional_scope_error_output.txt"
CONDITIONAL_TRY_SCOPE_ERROR_INPUT_FIXTURE = Path("src") / "format_conditional_try_scope_error_input.cpp"
CONDITIONAL_TRY_SCOPE_ERROR_OUTPUT_FIXTURE = Path("src") / "format_conditional_try_scope_error_output.txt"
CONDITIONAL_INITIALIZER_SCOPE_ERROR_INPUT_FIXTURE = Path("src") / "format_conditional_initializer_scope_error_input.cpp"
CONDITIONAL_INITIALIZER_SCOPE_ERROR_OUTPUT_FIXTURE = Path("src") / "format_conditional_initializer_scope_error_output.txt"
CONDITIONAL_ELSE_BINDING_ERROR_INPUT_FIXTURE = Path("src") / "format_conditional_else_binding_error_input.cpp"
CONDITIONAL_ELSE_BINDING_ERROR_OUTPUT_FIXTURE = Path("src") / "format_conditional_else_binding_error_output.txt"
ERROR_INPUT_FIXTURE = Path("src") / "format_error_input.cpp"
ERROR_OUTPUT_FIXTURE = Path("src") / "format_error_output.txt"
DIRECTIVE_TOKEN_ERROR_INPUT_FIXTURE = Path("src") / "format_directive_token_error_input.cpp"
DIRECTIVE_TOKEN_ERROR_OUTPUT_FIXTURE = Path("src") / "format_directive_token_error_output.txt"
TEMPLATE_ANGLE_ERROR_INPUT_FIXTURE = Path("src") / "format_template_angle_error_input.cpp"
TEMPLATE_ANGLE_ERROR_OUTPUT_FIXTURE = Path("src") / "format_template_angle_error_output.txt"
USERVER_FORMAT_CONFIG = TEST_ROOT / ".cpp-format-userver"
MACRO_ROLES_FORMAT_CONFIG = TEST_ROOT / ".cpp-format-macro-roles"
DEFAULT_FORMAT_CONFIG = TEST_ROOT / ".cpp-format"
OPTIMIZATION_FORMAT_CONFIG = TEST_ROOT / ".cpp-format-optimization"
CHAIN_FORMAT_CONFIG = TEST_ROOT / ".cpp-format-chain"
DSL_FORMAT_CONFIG = TEST_ROOT / ".cpp-format-dsl"
CONTINUATIONS_FORMAT_CONFIG = TEST_ROOT / ".cpp-format-continuations"
NON_ASCII_FORMAT_CONFIG = TEST_ROOT / ".cpp-format-non-ascii"
GOLDEN_FIXTURES = (
    ("default", INPUT_FIXTURE, OUTPUT_FIXTURE, None),
    ("control-comments", CONTROL_COMMENTS_INPUT_FIXTURE, CONTROL_COMMENTS_OUTPUT_FIXTURE, None),
    ("nested-template-calls", NESTED_TEMPLATE_CALLS_INPUT_FIXTURE, NESTED_TEMPLATE_CALLS_OUTPUT_FIXTURE, None),
    ("macros", MACROS_INPUT_FIXTURE, MACROS_OUTPUT_FIXTURE, None),
    ("macro-roles", UNCONFIGURED_MACROS_INPUT_FIXTURE, UNCONFIGURED_MACROS_OUTPUT_FIXTURE, MACRO_ROLES_FORMAT_CONFIG),
    ("preprocessor-eof", PREPROCESSOR_EOF_INPUT_FIXTURE, PREPROCESSOR_EOF_OUTPUT_FIXTURE, None),
    ("optimization", OPTIMIZATION_INPUT_FIXTURE, OPTIMIZATION_OUTPUT_FIXTURE, OPTIMIZATION_FORMAT_CONFIG),
    ("chain", CHAIN_INPUT_FIXTURE, CHAIN_OUTPUT_FIXTURE, CHAIN_FORMAT_CONFIG),
    ("dsl", DSL_INPUT_FIXTURE, DSL_OUTPUT_FIXTURE, DSL_FORMAT_CONFIG),
    ("continuations", CONTINUATIONS_INPUT_FIXTURE, CONTINUATIONS_OUTPUT_FIXTURE, CONTINUATIONS_FORMAT_CONFIG),
    ("forced-separators", FORCED_SEPARATORS_INPUT_FIXTURE, FORCED_SEPARATORS_OUTPUT_FIXTURE, CONTINUATIONS_FORMAT_CONFIG),
    ("non-ascii", NON_ASCII_INPUT_FIXTURE, NON_ASCII_OUTPUT_FIXTURE, NON_ASCII_FORMAT_CONFIG),
    ("userver", USERVER_INPUT_FIXTURE, USERVER_OUTPUT_FIXTURE, USERVER_FORMAT_CONFIG),
    ("ifdef", IFDEF_INPUT_FIXTURE, IFDEF_OUTPUT_FIXTURE, USERVER_FORMAT_CONFIG),
    ("unsupported", UNSUPPORTED_INPUT_FIXTURE, UNSUPPORTED_OUTPUT_FIXTURE, USERVER_FORMAT_CONFIG),
    ("includes-preserve-pragma", Path("src/format_includes_preserve_pragma_input.cpp"),
     Path("src/format_includes_preserve_pragma_output.cpp"), TEST_ROOT / ".cpp-format-includes-preserve"),
    ("includes-preserve-guard", Path("src/format_includes_preserve_guard_input.cpp"),
     Path("src/format_includes_preserve_guard_output.cpp"), TEST_ROOT / ".cpp-format-includes-preserve"),
    ("includes-sort-pragma", Path("src/format_includes_sort_pragma_input.cpp"),
     Path("src/format_includes_sort_pragma_output.cpp"), TEST_ROOT / ".cpp-format-includes-sort"),
    ("includes-sort-guard", Path("src/format_includes_sort_guard_input.cpp"),
     Path("src/format_includes_sort_guard_output.cpp"), TEST_ROOT / ".cpp-format-includes-sort"),
    ("macros-20", Path("src/format_macros_20_input.cpp"),
     Path("src/format_macros_20_output.cpp"), TEST_ROOT / ".cpp-format-macros-20"),
    ("macros-22", Path("src/format_macros_22_input.cpp"),
     Path("src/format_macros_22_output.cpp"), TEST_ROOT / ".cpp-format-macros-22"),
    ("colon-lists", Path("src/format_colon_lists_input.cpp"),
     Path("src/format_colon_lists_output.cpp"), TEST_ROOT / ".cpp-format-colon-lists"),
    ("tight-colons", Path("src/format_tight_colons_input.cpp"),
     Path("src/format_tight_colons_output.cpp"), TEST_ROOT / ".cpp-format-tight-colons"),
    ("tight-colons-comma-first", Path("src/format_tight_colons_input.cpp"),
     Path("src/format_tight_colons_comma_first_output.cpp"), TEST_ROOT / ".cpp-format-tight-colons-comma-first"),
    ("expanded-colon-lists", Path("src/format_expanded_colon_lists_input.cpp"),
     Path("src/format_expanded_colon_lists_output.cpp"), TEST_ROOT / ".cpp-format-expanded-colon-lists"),
    ("expanded-functions", Path("src/format_expanded_functions_input.cpp"),
     Path("src/format_expanded_functions_output.cpp"), TEST_ROOT / ".cpp-format-expanded-functions"),
    ("signatures", Path("src/format_signatures_input.cpp"),
     Path("src/format_signatures_output.cpp"), TEST_ROOT / ".cpp-format-signatures"),
    ("unpacked-parameters", Path("src/format_unpacked_parameters_input.cpp"),
     Path("src/format_unpacked_parameters_output.cpp"), TEST_ROOT / ".cpp-format-unpacked-parameters"),
    ("trailing-comments", Path("src/format_trailing_comments_input.cpp"),
     Path("src/format_trailing_comments_output.cpp"), TEST_ROOT / ".cpp-format-trailing-comments"),
    ("validation", Path("src/format_validation_input.cpp"),
     Path("src/format_validation_output.cpp"), TEST_ROOT / ".cpp-format-validation"),
)


@dataclass(frozen=True)
class DocumentationCodeExample:
    document: Path
    fence_line: int
    source: str
    config: str | None


def markdown_fence_end(lines: list[str], start: int, fence: str, document: Path) -> int:
    fence_character = re.escape(fence[0])
    closing_pattern = re.compile(rf"^{fence_character}{{{len(fence)},}}[ \t]*$")
    for index in range(start + 1, len(lines)):
        if closing_pattern.fullmatch(lines[index].rstrip("\r\n")):
            return index
    raise AssertionError(f"{document.relative_to(STRICTFMT_ROOT)}:{start + 1}: unclosed Markdown fence")


def documentation_code_examples() -> list[DocumentationCodeExample]:
    examples = []
    documents = (STRICTFMT_ROOT / "README.md", *sorted(DOCS_ROOT.glob("*.md")))
    for document in documents:
        with document.open(encoding="utf-8", newline="") as source:
            lines = source.read().splitlines(keepends=True)
        index = 0
        while index < len(lines):
            config = None
            if lines[index].rstrip("\r\n") == DOCUMENTATION_CONFIG_START:
                config_start = index
                index += 1
                config_lines = []
                while index < len(lines) and lines[index].rstrip("\r\n") != DOCUMENTATION_CONFIG_END:
                    config_lines.append(lines[index])
                    index += 1
                if index == len(lines):
                    relative = document.relative_to(STRICTFMT_ROOT)
                    raise AssertionError(f"{relative}:{config_start + 1}: unclosed .cpp-format comment")
                config = "".join(config_lines)
                index += 1
                if index == len(lines):
                    relative = document.relative_to(STRICTFMT_ROOT)
                    raise AssertionError(f"{relative}:{config_start + 1}: .cpp-format comment has no code fence")

            opening = MARKDOWN_FENCE_PATTERN.fullmatch(lines[index].rstrip("\r\n"))
            if opening is None:
                if config is not None:
                    relative = document.relative_to(STRICTFMT_ROOT)
                    raise AssertionError(
                        f"{relative}:{config_start + 1}: .cpp-format comment must immediately precede a code fence"
                    )
                index += 1
                continue

            fence = opening.group("fence")
            fence_end = markdown_fence_end(lines, index, fence, document)
            info = opening.group("info").strip().lower()
            language = info.split(maxsplit=1)[0] if info else ""
            if config is not None and language not in DOCUMENTATION_CPP_LANGUAGES:
                relative = document.relative_to(STRICTFMT_ROOT)
                raise AssertionError(
                    f"{relative}:{config_start + 1}: .cpp-format comment precedes non-C/C++ fence {language!r}"
                )
            if language in DOCUMENTATION_CPP_LANGUAGES:
                examples.append(
                    DocumentationCodeExample(
                        document=document,
                        fence_line=index + 1,
                        source="".join(lines[index + 1:fence_end]),
                        config=config,
                    )
                )
            index = fence_end + 1
    return examples


def format_command(args: tuple[str, ...], validate: bool) -> list[str]:
    validation = ["--validate"] if validate and not any(
        arg in {"--dump-syntax-tree", "--dump-break-tree"} for arg in args
    ) else []
    return [str(FORMAT_EXE), *FORMAT_EXE_ARGS, *validation, *args]


def native_format(
    *args: str, cwd: Path = STRICTFMT_ROOT, input_text: str | None = None, timeout: float | None = None,
    validate: bool = True
) -> subprocess.CompletedProcess[str]:
    return run_text_command(format_command(args, validate), cwd=cwd, input_text=input_text, timeout=timeout)


def native_format_bytes(
    *args: str, cwd: Path = STRICTFMT_ROOT, input_bytes: bytes | None = None, validate: bool = True
) -> subprocess.CompletedProcess[bytes]:
    return subprocess.run(
        format_command(args, validate),
        cwd=cwd,
        input=input_bytes,
        check=False,
        capture_output=True,
    )


def read_fixture(path: Path) -> str:
    return (TEST_ROOT / path).read_text(encoding="utf-8")


def fixture_loc(path: Path) -> str:
    return f"{len(read_fixture(path).splitlines()):,}"


def write_empty_ignore(root: Path) -> None:
    (root / ".cpp-format-ignore").write_text("", encoding="utf-8")


def join_lines(lines: list[bytes], line_ending: bytes) -> bytes:
    return line_ending.join(lines) + line_ending


def copy_default_config(root: Path) -> None:
    shutil.copyfile(DEFAULT_FORMAT_CONFIG, root / ".cpp-format")


def load_ignore_entries(root: Path) -> list[str]:
    ignore_file = root / ".cpp-format-ignore"
    if not ignore_file.exists():
        return []

    entries = []
    for line in ignore_file.read_text(encoding="utf-8").splitlines():
        entry = line.split("#", maxsplit=1)[0].replace("\\", "/").strip()
        while entry.startswith("./"):
            entry = entry[2:]
        entry = entry.rstrip("/")
        if entry:
            entries.append(entry.lower())
    return entries


def is_ignored_path(relative_path: Path, ignore_entries: list[str]) -> bool:
    normalized = relative_path.as_posix().lower()
    parts = normalized.split("/")
    for entry in ignore_entries:
        if "/" in entry:
            if normalized == entry or normalized.startswith(f"{entry}/"):
                return True
        elif entry in parts:
            return True
    return False


def discover_source_files(root: Path) -> list[Path]:
    ignore_entries = load_ignore_entries(root)
    sources = []
    for path in root.rglob("*"):
        if not path.is_file() or path.suffix.lower() not in SOURCE_SUFFIXES:
            continue
        relative = path.relative_to(root)
        if not is_ignored_path(relative, ignore_entries):
            sources.append(relative)
    return sorted(sources)


def read_files(root: Path, paths: list[Path]) -> dict[Path, bytes]:
    return {path: (root / path).read_bytes() for path in paths}


@contextmanager
def copied_fixtures(*paths: Path):
    build_dir = TEST_TEMP_ROOT
    build_dir.mkdir(exist_ok=True)

    with tempfile.TemporaryDirectory(prefix="format_fixtures_", dir=build_dir) as temp_dir:
        root = Path(temp_dir)
        copy_default_config(root)
        write_empty_ignore(root)
        copies = {}
        for path in paths:
            copied_path = root / path.name
            shutil.copyfile(TEST_ROOT / path, copied_path)
            copies[path] = copied_path
        yield copies


class FormatCommandTests(unittest.TestCase):
    maxDiff = None

    @classmethod
    def setUpClass(cls) -> None:
        TEST_TEMP_ROOT.mkdir(parents=True, exist_ok=True)

    def assert_no_unsupported_placement_warnings(self, result: subprocess.CompletedProcess[str]) -> None:
        self.assertNotIn(": warning at ", result.stderr)

    def test_version_prints_embedded_version(self) -> None:
        result = native_format("--version")

        self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
        self.assertEqual("", result.stderr)
        if EXPECTED_VERSION is None:
            self.assertRegex(result.stdout, r"^strictfmt [0-9A-Za-z][0-9A-Za-z.+-]*\n$")
        else:
            self.assertEqual(f"strictfmt {EXPECTED_VERSION}\n", result.stdout)

    def test_strictfmt_sources_are_formatted(self) -> None:
        result = native_format("--dry-run", "-r", "src")

        self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
        self.assertEqual("", result.stderr)

    def test_documentation_code_examples_are_canonically_formatted(self) -> None:
        examples = documentation_code_examples()
        self.assertGreater(len(examples), 0)

        TEST_TEMP_ROOT.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="format_documentation_", dir=TEST_TEMP_ROOT) as temp_dir:
            temp_root = Path(temp_dir)
            for number, example in enumerate(examples):
                relative = example.document.relative_to(STRICTFMT_ROOT)
                location = f"{relative}:{example.fence_line}"
                with self.subTest(location=location):
                    args = ["--stdin"]
                    if example.config is not None:
                        config = temp_root / f"example-{number}.cpp-format"
                        config.write_bytes(example.config.encode("utf-8"))
                        args.extend(("--style", str(config)))

                    expected = example.source.encode("utf-8")
                    result = native_format_bytes(*args, input_bytes=expected)

                    self.assertEqual(
                        0,
                        result.returncode,
                        msg=(
                            f"{location}\nstdout:\n{result.stdout.decode('utf-8', errors='replace')}\n\n"
                            f"stderr:\n{result.stderr.decode('utf-8', errors='replace')}"
                        ),
                    )
                    self.assertNotIn(b": warning at ", result.stderr)
                    self.assertEqual(expected, result.stdout, msg=location)

    def assert_external_project_sources_parse_without_warnings_and_format_idempotently(
        self,
        name: str,
        extra_sources: dict[Path, tuple[str, str]] | None = None,
        *,
        golden: bool = False,
    ) -> None:
        project_root = EXTERNAL_ROOT / name
        if not (project_root / ".cpp-format").exists():
            self.skipTest(f"external/{name} submodule is not initialized")

        extra_sources = extra_sources or {}
        source_files = [path for path in discover_source_files(project_root) if path not in extra_sources]
        self.assertGreater(len(source_files), 0)

        build_dir = TEST_TEMP_ROOT
        build_dir.mkdir(exist_ok=True)

        with tempfile.TemporaryDirectory(prefix=f"{name}_format_", dir=build_dir) as temp_dir:
            root = Path(temp_dir)
            shutil.copyfile(project_root / ".cpp-format", root / ".cpp-format")
            ignore_file = project_root / ".cpp-format-ignore"
            if ignore_file.exists():
                shutil.copyfile(ignore_file, root / ".cpp-format-ignore")
            else:
                write_empty_ignore(root)
            config_directories = {
                parent for relative in source_files + list(extra_sources) for parent in relative.parents
            }
            for directory in sorted(config_directories):
                config = project_root / directory / ".cpp-format"
                if config.is_file():
                    copied = root / directory / ".cpp-format"
                    copied.parent.mkdir(parents=True, exist_ok=True)
                    shutil.copyfile(config, copied)
            for relative in source_files:
                copied = root / relative
                copied.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(project_root / relative, copied)

            for relative, (prefix, suffix) in extra_sources.items():
                target = relative
                if prefix or suffix:
                    target = Path("__strictfmt_fragments") / relative.with_name(relative.name + ".cpp")
                copied = root / target
                copied.parent.mkdir(parents=True, exist_ok=True)
                copied.write_bytes(prefix.encode() + (project_root / relative).read_bytes() + suffix.encode())
                source_files.append(target)

            file_list = root / "sources.txt"
            file_list.write_text("".join(f"{path.as_posix()}\n" for path in source_files), encoding="utf-8")
            first_result = native_format("-n" if golden else "-i", "--files", str(file_list), cwd=root)

            self.assertEqual(
                0,
                first_result.returncode,
                msg=f"stdout:\n{first_result.stdout}\n\nstderr:\n{first_result.stderr}",
            )
            self.assertNotIn("parse failed", first_result.stderr)
            self.assert_no_unsupported_placement_warnings(first_result)

            after_first_pass = read_files(root, source_files)
            second_result = native_format("-i", "--files", str(file_list), cwd=root)

            self.assertEqual(
                0,
                second_result.returncode,
                msg=f"stdout:\n{second_result.stdout}\n\nstderr:\n{second_result.stderr}",
            )
            self.assertNotIn("parse failed", second_result.stderr)
            self.assert_no_unsupported_placement_warnings(second_result)
            after_second_pass = read_files(root, source_files)
            for relative in source_files:
                if after_first_pass[relative] != after_second_pass[relative]:
                    self.fail(f"{relative} changed on the second formatter pass")

    def test_text_transport_preserves_input_line_endings(self) -> None:
        for ending in ("\n", "\r\n", "\r"):
            with self.subTest(ending=repr(ending)):
                source = "// Ω" + ending + "int café;"
                result = run_text_command(
                    [sys.executable, "-c", "import sys; print(sys.stdin.buffer.read().hex())"],
                    input_text=source,
                )
                self.assertEqual(0, result.returncode, result.stderr)
                self.assertEqual(source.encode("utf-8").hex(), result.stdout.strip())

    def test_text_io_uses_utf8_independently_of_system_encoding(self) -> None:
        source = "// Ω 日本語\nint café = 1;\n"
        with (
            mock.patch("locale.getpreferredencoding", return_value="cp1252"),
            mock.patch("locale.getencoding", return_value="cp1252", create=True),
        ):
            result = native_format("--stdin", input_text=source, timeout=10)
        self.assertEqual(0, result.returncode, result.stderr)
        self.assertEqual(source, result.stdout)

    def test_preprocessor_directives_at_end_of_input(self) -> None:
        directives = (
            "#", "# /* empty */", "# // empty", "#pragma once", "#include <cstddef>",
            "#define VALUE 1", "#define EMPTY", "#define EMPTY_FUNCTION()",
        )
        for directive in directives:
            for ending in ("", "   ", " \\\n", " \\\r\n", " \\\n \\\n   "):
                with self.subTest(directive=directive, ending=ending):
                    source = directive + ending
                    result = native_format("--stdin", input_text=source)
                    expected = native_format("--stdin", input_text=source + "\n")
                    self.assertEqual(0, result.returncode, msg=result.stderr)
                    self.assertEqual(0, expected.returncode, msg=expected.stderr)
                    self.assertEqual(expected.stdout, result.stdout)
        for source in ("#if 1", '#define VALUE "unterminated'):
            with self.subTest(incomplete=source):
                result = native_format("--stdin", input_text=source)
                self.assertNotEqual(0, result.returncode)
                self.assertIn("parse failed", result.stderr)

    def test_raw_string_delimiter_length_limit(self) -> None:
        for prefix in ("", "L", "u8", "u", "U"):
            for length in (17, 32):
                with self.subTest(prefix=prefix, length=length):
                    delimiter = "a" * length
                    source = f'auto text = {prefix}R"{delimiter}(text){delimiter}";\n'
                    result = native_format("--stdin", input_text=source)
                    self.assertNotEqual(0, result.returncode)
                    self.assertIn("parse failed", result.stderr)

    def test_golden_inputs_format_to_expected_output(self) -> None:
        for name, source, expected, style in GOLDEN_FIXTURES:
            args = ["--stdin"]
            if style is not None:
                args.extend(("--style", str(style)))
            endings = {
                "control-comments": (b"\n", b"\r\n", b"\r"),
                "non-ascii": (b"\n", b"\r\n"),
            }.get(name, (b"\n",))
            for ending in endings:
                for validate in (False, True):
                    with self.subTest(name=name, line_ending=ending, validate=validate):
                        result = native_format_bytes(
                            *args, cwd=TEST_ROOT, validate=validate,
                            input_bytes=read_fixture(source).encode("utf-8").replace(b"\n", ending),
                        )
                        self.assertEqual(0, result.returncode, msg=result.stderr)
                        self.assertEqual(
                            read_fixture(expected).encode("utf-8").replace(b"\n", ending), result.stdout,
                        )
                        stderr = result.stderr.decode("utf-8").replace("\r\n", "\n")
                        warnings = read_fixture(UNSUPPORTED_WARNINGS_FIXTURE) if name == "unsupported" else ""
                        self.assertRegex(
                            stderr,
                            "^" + re.escape(warnings) +
                            r"Formatted stdin\. [\d,]+/[\d,]+ LOC changed\. Done in (?:\d+ms|\d+\.\d{3}s)\.\s*$",
                        )

    def test_golden_outputs_reparse_and_format_idempotently(self) -> None:
        for name, _, fixture, style in GOLDEN_FIXTURES:
            with self.subTest(name=name):
                args = ["--stdin"]
                if style is not None:
                    args.extend(("--style", str(style)))

                expected = read_fixture(fixture)
                result = native_format(*args, cwd=TEST_ROOT, input_text=expected)

                self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
                self.assertEqual(expected, result.stdout)
                if name != "unsupported":
                    self.assert_no_unsupported_placement_warnings(result)

    def test_conditional_header_items_preserve_enclosing_control_scope(self) -> None:
        bodies = (
            "#if MODE\nBefore(); if (inner)\n#else\nif (inner)\n#endif\nRun();\n",
            "#if MODE\nBefore(); if (inner)\n#else\nif (inner)\n#endif\n{ Run(); }\n",
            "#if MODE\nBefore(); if (inner) {\n#else\nif (inner) {\n#endif\nRun(); }\n",
            "#if MODE\nBefore(); if (inner) {\n#else\nif (inner) {\n#endif\nRun(); } else { Skip(); }\n",
            "if (inner)\n#if MODE\nBefore(); {\n#else\n{\n#endif\nRun(); }\n",
            "if (inner)\n#if MODE\n{\n#endif\nRun();\n#if MODE\n}\n#endif\n",
        )
        for body in bodies:
            with self.subTest(body=body):
                result = native_format(
                    "--stdin", "--style", str(USERVER_FORMAT_CONFIG), cwd=TEST_ROOT,
                    input_text="void Example() { if (outer)\n" + body + "}\n",
                )
                self.assertEqual(1, result.returncode, msg=result.stderr)
                self.assertEqual("", result.stdout)
                self.assertEqual(
                    "<stdin>: cannot add braces across conditional scope boundaries\n",
                    result.stderr,
                )

    def test_conditional_returns_preserve_enclosing_control_scope(self) -> None:
        for keyword in ("return", "co_return", "co_yield"):
            for prefix in ("", '"prefix "'):
                with self.subTest(keyword=keyword, prefix=prefix):
                    source = (
                        "void Example() { if (ready)\n" + keyword + " " + prefix + "\n"
                        '#if SELECT\n"one"; Following();\n#else\n"two";\n#endif\n}\n'
                    )
                    result = native_format(
                        "--stdin", "--style", str(USERVER_FORMAT_CONFIG),
                        cwd=TEST_ROOT, input_text=source,
                    )
                    self.assertEqual(1, result.returncode, msg=result.stderr)
                    self.assertEqual("", result.stdout)
                    self.assertEqual(
                        "<stdin>: cannot add braces across conditional scope boundaries\n",
                        result.stderr,
                    )

    def test_error_stdin_reports_expected_parse_errors(self) -> None:
        for source, expected in (
            (ERROR_INPUT_FIXTURE, ERROR_OUTPUT_FIXTURE),
            (CONDITIONAL_ELSE_BINDING_ERROR_INPUT_FIXTURE, CONDITIONAL_ELSE_BINDING_ERROR_OUTPUT_FIXTURE),
            (CONDITIONAL_INITIALIZER_SCOPE_ERROR_INPUT_FIXTURE, CONDITIONAL_INITIALIZER_SCOPE_ERROR_OUTPUT_FIXTURE),
            (CONDITIONAL_TRY_SCOPE_ERROR_INPUT_FIXTURE, CONDITIONAL_TRY_SCOPE_ERROR_OUTPUT_FIXTURE),
            (CONDITIONAL_SCOPE_ERROR_INPUT_FIXTURE, CONDITIONAL_SCOPE_ERROR_OUTPUT_FIXTURE),
            (DIRECTIVE_TOKEN_ERROR_INPUT_FIXTURE, DIRECTIVE_TOKEN_ERROR_OUTPUT_FIXTURE),
            (TEMPLATE_ANGLE_ERROR_INPUT_FIXTURE, TEMPLATE_ANGLE_ERROR_OUTPUT_FIXTURE),
        ):
            with self.subTest(source=source.name):
                result = native_format(
                    "--stdin",
                    "--style",
                    str(USERVER_FORMAT_CONFIG),
                    cwd=TEST_ROOT,
                    input_text=read_fixture(source),
                )
                self.assertEqual(1, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
                self.assertEqual("", result.stdout)
                self.assertEqual(read_fixture(expected), result.stderr)

    def test_stdin_filename_preserves_dependent_include_order(self) -> None:
        with tempfile.TemporaryDirectory(prefix="format_stdin_filename_", dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            nested = root / "nested"
            nested.mkdir()
            (nested / ".cpp-format").write_text(
                "IncludeCategories:\n  - Regex: '^<.*>$'\n    Priority: 1\n"
                "  - Regex: '^\".*\"$'\n    Priority: 2\n", encoding="utf-8"
            )
            source = nested / "widget.cpp"
            text = read_fixture(Path("src") / "format_stdin_main_include_input.cpp")
            expected = read_fixture(Path("src") / "format_stdin_main_include_output.cpp")
            for filename in (str(source), "nested/widget.cpp"):
                result = native_format("--stdin", "--stdin-filename", filename, cwd=root, input_text=text)
                self.assertEqual(0, result.returncode, msg=result.stderr)
                self.assertEqual(expected, result.stdout)
                second = native_format("-n", "--stdin", "--stdin-filename", filename, cwd=root, input_text=result.stdout)
                self.assertEqual(0, second.returncode, msg=second.stderr)
                self.assertFalse(source.exists())
            failure = native_format("--stdin", "--stdin-filename", str(source), cwd=root, input_text="int broken( {")
            self.assertEqual(1, failure.returncode)
            self.assertIn(str(source), failure.stderr)

    def test_main_include_detection_matches_source_filename(self) -> None:
        TEST_TEMP_ROOT.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="format_main_include_", dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            write_empty_ignore(root)
            config = root / ".cpp-format"
            config_text = (
                "IncludeCategories:\n"
                "  - Regex: '^\"first.hpp\"$'\n"
                "    Priority: -1\n"
                "  - Regex: '^<.*>$'\n"
                "    Priority: 1\n"
                "  - Regex: '^\".*\"$'\n"
                "    Priority: 2\n"
            )

            def check(filename: str, text: str, expected: str, extra_config: str = "") -> None:
                config.write_text(config_text + extra_config, encoding="utf-8")
                source = root / filename
                source.write_text(text, encoding="utf-8")
                result = native_format(str(source), cwd=root)
                self.assertEqual(0, result.returncode, msg=result.stderr)
                self.assertEqual(expected, result.stdout)
                via_stdin = native_format("--stdin", "--stdin-filename", filename, cwd=root, input_text=text)
                self.assertEqual(0, via_stdin.returncode, msg=via_stdin.stderr)
                self.assertEqual(expected, via_stdin.stdout)
                source.write_text(result.stdout, encoding="utf-8")
                second = native_format("-n", str(source), cwd=root)
                self.assertEqual(0, second.returncode, msg=f"{second.stdout}\n{second.stderr}")

            service_config = "IncludeIsMainRegex: '([-_](test|unittest))?$'\n"
            golden_input = read_fixture(MAIN_INCLUDE_INPUT_FIXTURE)
            golden_output = read_fixture(MAIN_INCLUDE_OUTPUT_FIXTURE)
            no_main_output = (
                "#include <algorithm>\n"
                "#include <vector>\n\n"
                '#include "../widget.hpp"\n'
                '#include "helper.hpp"\n'
                '#include "widget_extra.hpp"\n'
            )
            for filename in (
                "widget.c", "widget.cc", "widget.cpp", "widget.c++", "widget.cxx", "widget.m", "widget.mm",
                "widget_test.cpp", "widget_unittest.cc", "widget-test.cpp", "widget-unittest.cxx",
                "Widget_TEST.cpp", "widget.cu.cc", "widget_test.cu.cc",
            ):
                with self.subTest(filename=filename):
                    check(filename, golden_input, golden_output, service_config)
            for filename in (
                "widget.h", "widget.hh", "widget.hpp", "widget.hxx", "widget.h++",
                "widget.ipp", "widget.inl", "widget.tpp", "widget.CPP", "other.cpp", "widget_test_extra.cpp",
            ):
                with self.subTest(filename=filename):
                    check(filename, golden_input, no_main_output, service_config)

            for filename, target, suffix, is_main in (
                ("widgetTest.cpp", '"widget.hpp"', None, True),
                ("widget.cpp", '"widgetTest.hpp"', None, False),
                ("widget_test.cpp", '"widget.hpp"', "$", False),
                ("widget_more.cpp", '"widget.hpp"', "", True),
                ("widget_spec_more.cpp", '"widget.hpp"', "_spec", True),
                ("widget_spec.cpp", '"widget.hpp"', "(_spec)?$", True),
                ("widget_spec_more.cpp", '"widget.hpp"', "(_spec)?$", False),
                ("widget.cpp", '"Widget.hpp"', "$", True),
                ("widget.v2.cpp", '"widget.v2.hpp"', "$", True),
                ("widget.cpp", '"widget.v2.hpp"', "$", False),
                ("widgetXv2.cpp", '"widget.v2.hpp"', "", False),
                ("widget.cpp", '"widget.hpp"', "[", False),
                ("widget.cpp", "<widget.hpp>", "$", False),
            ):
                with self.subTest(filename=filename, target=target, suffix=suffix):
                    directive = "#include " + target + "\n"
                    text = "#include <vector>\n" + directive
                    expected = (
                        directive + "\n#include <vector>\n" if is_main else
                        "#include <vector>\n" + ("\n" if target.startswith('"') else "") + directive
                    )
                    extra = "" if suffix is None else f"IncludeIsMainRegex: '{suffix}'\n"
                    check(filename, text, expected, extra)

            with self.subTest(name="angle main include"):
                check(
                    "widget.cpp", "#include <vector>\n#include <widget.hpp>\n",
                    "#include <widget.hpp>\n\n#include <vector>\n", "MainIncludeChar: AngleBracket\n",
                )
            with self.subTest(name="first match and negative category"):
                check(
                    "widget.cpp",
                    '#include "other/widget.hpp"\n#include <vector>\n#include "widget.hpp"\n#include "first.hpp"\n',
                    '#include "first.hpp"\n\n#include "other/widget.hpp"\n\n#include <vector>\n\n#include "widget.hpp"\n',
                )
            with self.subTest(name="only first include run"):
                check(
                    "widget.cpp",
                    '#include <vector>\n\n// Later includes.\n#include "widget.hpp"\n#include <algorithm>\n',
                    '#include <vector>\n\n// Later includes.\n#include <algorithm>\n\n#include "widget.hpp"\n',
                )

    def test_file_argument_formats_to_stdout(self) -> None:
        with copied_fixtures(OUTPUT_FIXTURE) as fixtures:
            result = native_format(str(fixtures[OUTPUT_FIXTURE]))

        self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
        self.assertEqual(read_fixture(OUTPUT_FIXTURE), result.stdout)
        self.assertRegex(
            result.stderr,
            rf"Formatted 0/1 file\. 0/{fixture_loc(OUTPUT_FIXTURE)} LOC changed\. Done in (?:\d+ms|\d+\.\d{{3}}s)\.\s*$",
        )

    def test_dry_run_accepts_idempotent_file_and_rejects_unformatted_file(self) -> None:
        with copied_fixtures(INPUT_FIXTURE, OUTPUT_FIXTURE) as fixtures:
            ok_result = native_format("--dry-run", str(fixtures[OUTPUT_FIXTURE]))

            self.assertEqual(0, ok_result.returncode, msg=f"stdout:\n{ok_result.stdout}\n\nstderr:\n{ok_result.stderr}")
            self.assertRegex(
                ok_result.stdout,
                rf"Checked 1 file\. 0/{fixture_loc(OUTPUT_FIXTURE)} LOC will change\. Done in (?:\d+ms|\d+\.\d{{3}}s)\.\s*$",
            )

            bad_result = native_format("--dry-run", str(fixtures[INPUT_FIXTURE]))

            self.assertEqual(1, bad_result.returncode, msg=f"stdout:\n{bad_result.stdout}\n\nstderr:\n{bad_result.stderr}")
            self.assertIn("Formatting is required for 1/1 file.", bad_result.stdout)
            self.assertRegex(
                bad_result.stdout,
                rf"Formatting is required for 1/1 file\. [\d,]+/{fixture_loc(INPUT_FIXTURE)} LOC will change\. Done in (?:\d+ms|\d+\.\d{{3}}s)\.\s*$",
            )

    def test_diff_outputs_unified_diff_and_uses_dry_run_exit_codes(self) -> None:
        build_dir = TEST_TEMP_ROOT
        build_dir.mkdir(exist_ok=True)

        with tempfile.TemporaryDirectory(prefix="format_diff_", dir=build_dir) as temp_dir:
            root = Path(temp_dir)
            copy_default_config(root)
            write_empty_ignore(root)
            source = root / "value.cpp"
            source.write_text("int value=1;\n", encoding="utf-8")

            changed = native_format("--diff", str(source), cwd=root)

            self.assertEqual(1, changed.returncode, msg=f"stdout:\n{changed.stdout}\n\nstderr:\n{changed.stderr}")
            self.assertEqual(
                "--- value.cpp\n"
                "+++ value.cpp\n"
                "@@ -1 +1 @@\n"
                "-int value=1;\n"
                "+int value = 1;\n",
                changed.stdout,
            )
            self.assertIn("Formatting is required for 1/1 file. 1/1 LOC will change. Done in ", changed.stderr)
            self.assertEqual("int value=1;\n", source.read_text(encoding="utf-8"))

            source.write_text("int value = 1;\n", encoding="utf-8")
            clean = native_format("--diff", str(source), cwd=root)

            self.assertEqual(0, clean.returncode, msg=f"stdout:\n{clean.stdout}\n\nstderr:\n{clean.stderr}")
            self.assertEqual("", clean.stdout)
            self.assertRegex(clean.stderr, r"Checked 1 file\. 0/1 LOC will change\. Done in (?:\d+ms|\d+\.\d{3}s)\.\s*$")

    def test_changed_line_summary_across_file_modes(self) -> None:
        TEST_TEMP_ROOT.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="format_summary_", dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            copy_default_config(root)
            write_empty_ignore(root)
            source = root / "changed.cpp"
            clean = root / "clean.cpp"
            clean.write_text("int clean = 0;\n", encoding="utf-8")
            original = "int keep = 0;\nint change=1;\nint last = 2;\n"
            formatted = original.replace("change=1", "change = 1")
            for mode in ((), ("-i",), ("-n",), ("--dry-run",), ("--diff",)):
                with self.subTest(mode=mode):
                    source.write_text(original, encoding="utf-8")
                    result = native_format(*mode, "--concurrency", "2", str(source), str(clean), cwd=root)
                    checking = mode in (("-n",), ("--dry-run",), ("--diff",))
                    summary = result.stderr if mode in ((), ("--diff",)) else result.stdout
                    self.assertEqual(int(checking), result.returncode, msg=result.stderr)
                    action = "Formatting is required for" if checking else "Formatted"
                    change_verb = "will change" if checking else "changed"
                    self.assertRegex(
                        summary,
                        rf"^{action} 1/2 files\. 1/4 LOC {change_verb}\. Done in (?:\d+ms|\d+\.\d{{3}}s)\.\s*$",
                    )
                    self.assertEqual(
                        formatted if mode == ("-i",) else original, source.read_text(encoding="utf-8")
                    )
                    if not mode:
                        self.assertEqual(formatted + "int clean = 0;\n", result.stdout)

    def test_changed_line_summary_counts_replacements_additions_and_removals(self) -> None:
        cases = (
            ("empty", "", 0),
            ("unchanged", "int keep = 0;\n", 0),
            ("final newline", "int keep = 0;", 1),
            ("expansion", "void Test(){First();Second();}\n", 4),
            ("contraction", "int Test() {\n    return 1;\n}\n", 3),
            ("blank removal", "int first = 0;\n\n\nint last = 1;\n", 1),
            ("distant synchronization", "\n" * 80 + "int keep = 0;\n", 80),
            ("trailing removals", "int keep = 0;\n" + "\n" * 80, 80),
            ("consecutive replacements", "".join(f"int value{index}=0;\n" for index in range(80)), 80),
            (
                "separate blocks",
                "int One() {\n    return 1;\n}\n\nint keep = 0;\n\nvoid Test(){First();Second();}\n",
                7,
            ),
        )
        for name, source, changed in cases:
            for mode in ((), ("-n",), ("--diff",)):
                with self.subTest(name=name, mode=mode):
                    result = native_format(*mode, "--stdin", input_text=source)
                    summary = result.stdout if mode == ("-n",) else result.stderr
                    self.assertEqual(int(bool(mode) and changed > 0), result.returncode, msg=result.stderr)
                    change_verb = "will change" if mode else "changed"
                    self.assertIn(f"stdin. {changed}/{len(source.splitlines())} LOC {change_verb}. Done in ", summary)

    def test_diff_supports_stdin_and_marks_a_missing_final_newline(self) -> None:
        result = native_format("--diff", "--stdin", input_text="int value=1;")

        self.assertEqual(1, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
        self.assertEqual(
            "--- <stdin>\n"
            "+++ <stdin>\n"
            "@@ -1 +1 @@\n"
            "-int value=1;\n"
            "\\ No newline at end of file\n"
            "+int value = 1;\n",
            result.stdout,
        )
        self.assertIn("Formatting is required for stdin", result.stderr)

    def test_diff_separates_distant_changes_into_clear_hunks(self) -> None:
        result = native_format(
            "--diff",
            "--stdin",
            input_text=(
                "void Test() {\n"
                "    int first=1;\n"
                "    Keep1();\n"
                "    Keep2();\n"
                "    Keep3();\n"
                "    Keep4();\n"
                "    Keep5();\n"
                "    Keep6();\n"
                "    Keep7();\n"
                "    int second=2;\n"
                "}\n"
            ),
        )

        self.assertEqual(1, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
        self.assertEqual(2, result.stdout.count("@@ -"))
        self.assertIn("-    int first=1;\n+    int first = 1;\n", result.stdout)
        self.assertIn("-    int second=2;\n+    int second = 2;\n", result.stdout)

    def test_files_option_reads_newline_file_list(self) -> None:
        build_dir = TEST_TEMP_ROOT
        build_dir.mkdir(exist_ok=True)

        with tempfile.TemporaryDirectory(prefix="format_files_", dir=build_dir) as temp_dir:
            root = Path(temp_dir)
            copy_default_config(root)
            write_empty_ignore(root)
            source = root / OUTPUT_FIXTURE.name
            shutil.copyfile(TEST_ROOT / OUTPUT_FIXTURE, source)
            file_list = root / "files.txt"
            file_list.write_text(f"{source}\n\n", encoding="utf-8")

            result = native_format("--dry-run", "--concurrency", "1", "--files", str(file_list))

            self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
            self.assertRegex(
                result.stdout,
                rf"Checked 1 file\. 0/{fixture_loc(OUTPUT_FIXTURE)} LOC will change\. Done in (?:\d+ms|\d+\.\d{{3}}s)\.\s*$",
            )

    def test_recursive_option_discovers_cpp_and_headers(self) -> None:
        build_dir = TEST_TEMP_ROOT
        build_dir.mkdir(exist_ok=True)

        with tempfile.TemporaryDirectory(prefix="format_recursive_", dir=build_dir) as temp_dir:
            root = Path(temp_dir)
            nested = root / "src" / "nested"
            nested.mkdir(parents=True)
            shutil.copyfile(STRICTFMT_ROOT / ".cpp-format", root / ".cpp-format")
            (root / ".cpp-format-ignore").write_text("ignored\n", encoding="utf-8")
            suffixes = [
                ".c",
                ".cc",
                ".cpp",
                ".cxx",
                ".c++",
                ".h",
                ".hh",
                ".hpp",
                ".hxx",
                ".h++",
                ".ipp",
                ".inl",
                ".tpp",
            ]
            for index, suffix in enumerate(suffixes):
                (nested / f"sample_{index}{suffix}").write_text("#pragma once\n", encoding="utf-8")
            (nested / "sample.txt").write_text("int ignored(){return 1;}\n", encoding="utf-8")
            ignored = root / "ignored"
            ignored.mkdir()
            (ignored / "ignored.cpp").write_text("int ignored(){return 1;}\n", encoding="utf-8")

            result = native_format("--dry-run", "-r", ".", cwd=root)

            self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
            self.assertRegex(result.stdout, r"Checked 13 files\. 0/13 LOC will change\. Done in (?:\d+ms|\d+\.\d{3}s)\.\s*$")

    def test_ytsaurus_submodule(self) -> None:
        project = EXTERNAL_ROOT / "ytsaurus"
        wrapper = Path("yql/essentials/parser/pg_wrapper")
        build_lists = {"pg_include_dirs.inc", "pg_kernel_sources.inc", "pg_sources.inc"}
        extra_sources = {
            path.relative_to(project): ("", "")
            for path in (project / wrapper).glob("pg_*.inc")
            if path.name not in build_lists
        }
        for name in ("fields", "repeated_fields"):
            extra_sources[Path(f"library/cpp/protobuf/json/ut/{name}.incl")] = ("", "")
        for name in ("build_info", "sandbox"):
            extra_sources[Path(f"library/cpp/build_info/{name}.cpp.in")] = ("", "")
        extra_sources[wrapper / "pg_aggs_register.inc"] = ("void Register() {\n", "\n}\n")
        extra_sources[Path("library/cpp/type_info/tz/is_valid_gen.h")] = ("bool IsValid() {\n", "\n}\n")
        for relative in (
            "library/cpp/type_info/tz/tz_gen.h",
            "library/cpp/hyperloglog/hyperloglog_corrections.inc",
            "yql/essentials/public/langver/yql_langver_list.inc",
            "yql/essentials/parser/pg_catalog/columns.generated.h",
            "yql/essentials/parser/pg_catalog/pg_class.generated.h",
            "yql/essentials/parser/pg_catalog/pg_collation_icu.generated.h",
            "yql/essentials/parser/pg_catalog/postgis_procs.h",
            "yql/essentials/parser/pg_catalog/safe_procs.h",
            "yql/essentials/parser/pg_catalog/used_procs.h",
        ):
            extra_sources[Path(relative)] = ("auto values = {\n", "\n};\n")
        self.assert_external_project_sources_parse_without_warnings_and_format_idempotently(
            "ytsaurus", extra_sources
        )

    def test_userver_submodule(self) -> None:
        self.assert_external_project_sources_parse_without_warnings_and_format_idempotently("userver")

    def test_casedash_submodule(self) -> None:
        self.assert_external_project_sources_parse_without_warnings_and_format_idempotently("casedash", golden=True)

    def test_googletest_submodule(self) -> None:
        self.assert_external_project_sources_parse_without_warnings_and_format_idempotently("googletest")

    def test_pfr_submodule(self) -> None:
        self.assert_external_project_sources_parse_without_warnings_and_format_idempotently("pfr")

    def test_streamed_recursive_results_keep_input_output_order(self) -> None:
        TEST_TEMP_ROOT.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="format_discovery_order_", dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            copy_default_config(root)
            write_empty_ignore(root)
            contents = {
                "second.cpp": "int second=2;\n",
                "first.cpp": "int first=1;\n",
                "z/last.cpp": "int last=4;\n",
                "a/early.cpp": "int early=3;\n",
            }
            for path, source in contents.items():
                file = root / path
                file.parent.mkdir(exist_ok=True)
                file.write_text(source, encoding="utf-8")
            args = ("--concurrency", "2", "second.cpp", "first.cpp", "-r", "z", "-r", "a")
            formatted = native_format(*args, cwd=root)
            self.assertEqual(0, formatted.returncode, msg=formatted.stderr)
            self.assertEqual(
                "int second = 2;\nint first = 1;\nint early = 3;\nint last = 4;\n", formatted.stdout
            )
            diff = native_format("--diff", *args, cwd=root)
            self.assertEqual(1, diff.returncode, msg=diff.stderr)
            self.assertEqual(
                ["second.cpp", "first.cpp", "a/early.cpp", "z/last.cpp"],
                re.findall(r"^--- (.+)$", diff.stdout, re.MULTILINE),
            )

    def test_late_discovery_error_prevents_output_and_in_place_writes(self) -> None:
        TEST_TEMP_ROOT.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="format_discovery_error_", dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            copy_default_config(root)
            write_empty_ignore(root)
            valid = root / "valid"
            invalid = root / "invalid"
            valid.mkdir()
            invalid.mkdir()
            original = "int value=1;\n"
            source = valid / "value.cpp"
            source.write_text(original, encoding="utf-8")
            (invalid / "value.cpp").write_text(original, encoding="utf-8")
            (invalid / ".cpp-format").write_text("ColumnLimit: invalid\n", encoding="utf-8")
            for mode in ((), ("-i",), ("--diff",)):
                for second_root in ("invalid", "missing"):
                    with self.subTest(mode=mode, second_root=second_root):
                        result = native_format(*mode, "-r", "valid", "-r", second_root, cwd=root)
                        self.assertEqual(2, result.returncode, msg=result.stderr)
                        self.assertEqual("", result.stdout)
                        self.assertEqual(original, source.read_text(encoding="utf-8"))

    def test_concurrency_one_preserves_file_list_output_order(self) -> None:
        build_dir = TEST_TEMP_ROOT
        build_dir.mkdir(exist_ok=True)

        with tempfile.TemporaryDirectory(prefix="format_order_", dir=build_dir) as temp_dir:
            root = Path(temp_dir)
            shutil.copyfile(STRICTFMT_ROOT / ".cpp-format", root / ".cpp-format")
            write_empty_ignore(root)
            first = root / "first.cpp"
            second = root / "second.cpp"
            first.write_text("int first(){return 1;}\n", encoding="utf-8")
            second.write_text("int second(){return 2;}\n", encoding="utf-8")
            file_list = root / "files.txt"
            file_list.write_text(f"{second}\n{first}\n", encoding="utf-8")

            result = native_format("--concurrency", "1", "--files", str(file_list), cwd=root)

            self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
            self.assertEqual(
                "int second() { return 2; }\n"
                "int first() { return 1; }\n",
                result.stdout,
            )
            self.assertRegex(result.stderr, r"Formatted 2/2 files\. 2/2 LOC changed\. Done in (?:\d+ms|\d+\.\d{3}s)\.\s*$")

    def test_verbose_reports_each_file_start_and_completion(self) -> None:
        build_dir = TEST_TEMP_ROOT
        build_dir.mkdir(exist_ok=True)

        with tempfile.TemporaryDirectory(prefix="format_verbose_", dir=build_dir) as temp_dir:
            root = Path(temp_dir)
            shutil.copyfile(STRICTFMT_ROOT / ".cpp-format", root / ".cpp-format")
            write_empty_ignore(root)
            first = root / "first.cpp"
            second = root / "second.cpp"
            first.write_text("int first(){return 1;}\n", encoding="utf-8")
            second.write_text("int second(){return 2;}\n", encoding="utf-8")

            result = native_format("--verbose", "--concurrency", "1", str(first), str(second), cwd=root)

            self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
            escaped_first = re.escape(first.resolve().as_posix())
            escaped_second = re.escape(second.resolve().as_posix())
            self.assertRegex(
                result.stderr,
                rf"^\[1/[12]\+?\] Formatting {escaped_first}\n"
                rf"\[1/[12]\+?\] Finished {escaped_first} in (?:\d+ms|\d+\.\d{{3}}s)\n"
                rf"\[2/2\+?\] Formatting {escaped_second}\n"
                rf"\[2/2\+?\] Finished {escaped_second} in (?:\d+ms|\d+\.\d{{3}}s)\n"
                rf"Formatted 2/2 files\. 2/2 LOC changed\. Done in (?:\d+ms|\d+\.\d{{3}}s)\.\s*$",
            )

    def test_in_place_formats_file(self) -> None:
        build_dir = TEST_TEMP_ROOT
        build_dir.mkdir(exist_ok=True)

        with tempfile.TemporaryDirectory(prefix="format_in_place_", dir=build_dir) as temp_dir:
            root = Path(temp_dir)
            shutil.copyfile(STRICTFMT_ROOT / ".cpp-format", root / ".cpp-format")
            write_empty_ignore(root)
            source = root / "sample.cpp"
            source.write_text("int main(){return 1;}\n", encoding="utf-8")

            result = native_format("-i", str(source), cwd=root)

            self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
            self.assertEqual("int main() { return 1; }\n", source.read_text(encoding="utf-8").replace("\r\n", "\n"))
            self.assertIn("Formatted 1/1 file. 1/1 LOC changed. Done in ", result.stdout)

    def test_in_place_preserves_unambiguous_line_endings(self) -> None:
        build_dir = TEST_TEMP_ROOT
        build_dir.mkdir(exist_ok=True)

        with tempfile.TemporaryDirectory(prefix="format_line_endings_", dir=build_dir) as temp_dir:
            root = Path(temp_dir)
            shutil.copyfile(STRICTFMT_ROOT / ".cpp-format", root / ".cpp-format")
            write_empty_ignore(root)
            input_lines = [b"int main(){", b"return 1;", b"}"]
            expected_lines = [b"int main() { return 1; }"]
            cases = [
                ("lf", b"\n"),
                ("crlf", b"\r\n"),
                ("cr", b"\r"),
            ]
            for name, line_ending in cases:
                with self.subTest(name=name):
                    source = root / f"sample_{name}.cpp"
                    source.write_bytes(join_lines(input_lines, line_ending))

                    result = native_format_bytes("-i", str(source), cwd=root)

                    self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout!r}\n\nstderr:\n{result.stderr!r}")
                    self.assertEqual(join_lines(expected_lines, line_ending), source.read_bytes())
                    self.assertIn(b"3/3 LOC changed", result.stdout)

    def test_in_place_normalizes_mixed_line_endings_to_platform_default(self) -> None:
        build_dir = TEST_TEMP_ROOT
        build_dir.mkdir(exist_ok=True)

        with tempfile.TemporaryDirectory(prefix="format_mixed_line_endings_", dir=build_dir) as temp_dir:
            root = Path(temp_dir)
            shutil.copyfile(STRICTFMT_ROOT / ".cpp-format", root / ".cpp-format")
            write_empty_ignore(root)
            source = root / "sample.cpp"
            source.write_bytes(b"int main() {\r\n    return 1;\n}\r\n")

            result = native_format_bytes("-i", str(source), cwd=root)

            self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout!r}\n\nstderr:\n{result.stderr!r}")
            self.assertEqual(
                join_lines([b"int main() { return 1; }"], PLATFORM_LINE_ENDING),
                source.read_bytes(),
            )

    def test_pretty_printer_does_not_hard_code_crlf_line_break_searches(self) -> None:
        pretty_printer = PRETTY_PRINTER_SOURCE.read_text(encoding="utf-8")

        self.assertNotIn('"\\r\\n"', pretty_printer)

    def test_generated_parser_rejects_upstream_index_overflow(self) -> None:
        validate = runpy.run_path(str(GRAMMAR_REGENERATOR))["validate_generated_parser_indexes"]

        def parser_source(state_count: int, action_index: int) -> str:
            return (
                f"#define STATE_COUNT {state_count}\n"
                "static const TSParseActionEntry ts_parse_actions[] = {\n"
                f"  [{action_index}] = {{.entry = {{.count = 1, .reusable = true}}}},\n"
                "};\n"
            )

        validate(parser_source(65_536, 65_535))
        for state_count, action_index in ((65_537, 0), (1, 65_536)):
            with self.subTest(state_count=state_count, action_index=action_index):
                diagnostic = io.StringIO()
                with redirect_stderr(diagnostic), self.assertRaises(SystemExit):
                    validate(parser_source(state_count, action_index))
                self.assertIn("16-bit", diagnostic.getvalue())

    def test_lexer_mode_compaction_requires_upstream_field_order(self) -> None:
        compact = runpy.run_path(str(GRAMMAR_REGENERATOR))["compact_lex_mode_table"]
        header = "typedef struct { uint16_t lex_state; uint16_t external_lex_state; } TSLexMode;"
        source = (
            "static const TSLexMode ts_lex_modes[STATE_COUNT] = {\n"
            "  [0] = {.lex_state = 12, .external_lex_state = 3},\n"
            "  [1] = {.lex_state = 9},\n"
            "  [2] = {(TSStateId)(-1)},\n"
            "};\n"
        )
        result = compact(source, header)
        self.assertIn("[0]={12,3},", result)
        self.assertIn("[1]={9,0},", result)
        self.assertIn("[2] = {(TSStateId)(-1)},", result)
        incompatible = header.replace("uint16_t lex_state; uint16_t external_lex_state;",
                                      "uint16_t external_lex_state; uint16_t lex_state;")
        diagnostic = io.StringIO()
        with redirect_stderr(diagnostic), self.assertRaises(SystemExit):
            compact(source, incompatible)
        self.assertIn("unexpected upstream TSLexMode fields", diagnostic.getvalue())

    def test_parse_table_compaction_preserves_index_gaps_and_jumps(self) -> None:
        compact = runpy.run_path(str(GRAMMAR_REGENERATOR))["compact_contiguous_parse_entries"]
        source = "[3]={[4]=9,[5]=8,[2]=7,[3]=6,[8]=1,},[9]={[0]=0,[1]=12,[4]=10,}"
        expected = "[3]={[4]=9,8,[2]=7,6,[8]=1,},[9]={0,12,[4]=10,}"
        self.assertEqual(expected, compact(source))
        self.assertEqual(expected, compact(expected))
        diagnostic = io.StringIO()
        with redirect_stderr(diagnostic), self.assertRaises(SystemExit):
            compact("[0]={[0]=UNKNOWN,}")
        self.assertIn("unexpected row initializer", diagnostic.getvalue())

    def test_grammar_has_only_reviewed_lexical_terminals(self) -> None:
        result = run_text_command(
            [sys.executable, str(GRAMMAR_REGENERATOR), "--validate-structure-only"], cwd=STRICTFMT_ROOT
        )

        self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")

    def test_dump_prints_format_model_for_small_source(self) -> None:
        build_dir = TEST_TEMP_ROOT
        build_dir.mkdir(exist_ok=True)

        with tempfile.TemporaryDirectory(prefix="format_dump_", dir=build_dir) as temp_dir:
            root = Path(temp_dir)
            copy_default_config(root)
            source = root / "sample.cpp"
            source.write_text("int main(){return 1;}\n", encoding="utf-8")

            result = native_format("--dump-syntax-tree", str(source), cwd=root)

            self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
            self.assertEqual("", result.stderr)
            self.assertIn("kind: TranslationUnit\n", result.stdout)
            self.assertIn("- kind: FunctionDefinition\n", result.stdout)
            self.assertIn("text: \"main\"", result.stdout)
            self.assertIn("- kind: KeywordReturn\n", result.stdout)

    def test_friend_operator_bodies_remain_structured(self) -> None:
        source = (
            "struct FriendOperators {\n"
            "[[maybe_unused]] friend bool operator==(const char* lhs, FriendOperators) "
            "{ return *lhs == '\\0'; }\n"
            "[[maybe_unused]] friend bool operator!=(const char* lhs, FriendOperators) "
            "{ return *lhs != '\\0'; }\n"
            "};\n"
        )
        dump = native_format("--stdin", "--dump-syntax-tree", input_text=source)

        self.assertEqual(0, dump.returncode, msg=f"stdout:\n{dump.stdout}\n\nstderr:\n{dump.stderr}")
        self.assertEqual(2, dump.stdout.count("- kind: FunctionDefinition\n"))
        self.assertEqual(2, dump.stdout.count("- kind: CompoundStatement\n"))
        self.assertEqual(2, dump.stdout.count("- kind: ReturnStatement\n"))
        self.assertNotIn("RawMacroReplacement", dump.stdout)

        formatted = native_format("--stdin", input_text=source)
        self.assertEqual(0, formatted.returncode, msg=f"stdout:\n{formatted.stdout}\n\nstderr:\n{formatted.stderr}")
        self.assertEqual(
            "struct FriendOperators {\n"
            "    [[maybe_unused]] friend bool operator==(const char* lhs, FriendOperators) { return *lhs == '\\0'; }\n"
            "    [[maybe_unused]] friend bool operator!=(const char* lhs, FriendOperators) { return *lhs != '\\0'; }\n"
            "};\n",
            formatted.stdout,
        )

    def test_bitfield_width_uses_longest_constant_expression(self) -> None:
        source = (
            "inline int alternative = 1;\n"
            "struct Bits {\n"
            "unsigned greedy : true ? 3 : alternative = 2;\n"
            "unsigned bounded : (true ? 3 : alternative) = 2;\n"
            "};\n"
        )
        dump = native_format("--stdin", "--dump-syntax-tree", input_text=source)

        self.assertEqual(0, dump.returncode, msg=f"stdout:\n{dump.stdout}\n\nstderr:\n{dump.stderr}")
        greedy, bounded = dump.stdout.split('text: "bounded"')
        self.assertEqual(1, greedy.count("- kind: AssignmentExpression\n"))
        self.assertNotIn("AssignmentExpression", bounded)

    def test_contextual_names_keep_module_directives_structured(self) -> None:
        source = "module;\nexport module example;\nimport other.module;\nexport import :detail;\n"
        dump = native_format("--stdin", "--dump-syntax-tree", input_text=source)

        self.assertEqual(0, dump.returncode, msg=f"stdout:\n{dump.stdout}\n\nstderr:\n{dump.stderr}")
        self.assertEqual(4, dump.stdout.count("- kind: Declaration\n"))
        self.assertEqual(4, dump.stdout.count("- kind: LexicalToken\n"))

    def test_dump_reads_stdin_source(self) -> None:
        result = native_format("--stdin", "--dump-syntax-tree", input_text="int value(){return 2;}\n")

        self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
        self.assertEqual("", result.stderr)
        self.assertIn("kind: TranslationUnit\n", result.stdout)
        self.assertIn("text: \"value\"", result.stdout)
        self.assertIn("text: \"2\"", result.stdout)

        reversed_result = native_format("--dump-syntax-tree", "--stdin", input_text="int other(){return 3;}\n")

        self.assertEqual(
            0,
            reversed_result.returncode,
            msg=f"stdout:\n{reversed_result.stdout}\n\nstderr:\n{reversed_result.stderr}",
        )
        self.assertIn("text: \"other\"", reversed_result.stdout)

    def test_callable_template_ambiguity_is_resolved_by_grammar(self) -> None:
        cases = (
            ("(a+b)<Outer<Inner<c>>>(d)", 3, 1),
            ("(a+b)<c>(d)<e>(f)", 2, 1),
            ("((a+b)<c)>(d)", 0, 3),
        )
        for expression, template_lists, binary_expressions in cases:
            with self.subTest(expression=expression):
                result = native_format(
                    "--stdin",
                    "--dump-syntax-tree",
                    input_text=f"auto f(){{return {expression};}}\n",
                )

                self.assertEqual(
                    0,
                    result.returncode,
                    msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}",
                )
                self.assertEqual(template_lists, result.stdout.count("- kind: TemplateArgumentList\n"))
                self.assertEqual(binary_expressions, result.stdout.count("- kind: BinaryExpression\n"))

    def test_declaration_template_ambiguity_is_resolved_by_grammar(self) -> None:
        source = "void f(){box<a,b> c;(box<a),(b>c);}\n"
        result = native_format("--stdin", "--dump-syntax-tree", input_text=source)

        self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
        self.assertEqual(1, result.stdout.count("- kind: Declaration\n"))
        self.assertEqual(1, result.stdout.count("- kind: TemplateArgumentList\n"))
        self.assertEqual(1, result.stdout.count("- kind: CommaExpression\n"))
        self.assertEqual(2, result.stdout.count("- kind: BinaryExpression\n"))

    def test_break_tree_dump_shows_costs_and_final_lambda_discount(self) -> None:
        result = native_format(
            "--stdin",
            "--dump-break-tree",
            input_text=(
                "Vector<int> func(int a);\n"
                "void edge(int value){First();Second();}\n"
                "void f(){make<int>(value);"
                "visit(items,[](const auto& item){return Serialize(item);});}\n"
            ),
        )

        self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
        self.assertEqual("", result.stderr)
        self.assertIn('tokens: "Vector<int> func(int a);"\n', result.stdout)
        self.assertIn("kind: FunctionSignature\n", result.stdout)
        self.assertRegex(result.stdout, r"raw-depth: 0\n\s+surcharge: 5\n\s+discount: 0\n\s+effective-cost: 5\n")
        self.assertRegex(result.stdout, r"raw-depth: 3\n\s+surcharge: 3\n\s+discount: 0\n\s+effective-cost: 6\n")
        boundary = result.stdout.split('tokens: "void edge(int value) {"\n', 1)[1].split("---", 1)[0]
        self.assertRegex(
            boundary,
            r"tree:\n  kind: BodyHeader\n  id: \d+\n  raw-depth: 0\n  surcharge: 6\n"
            r"  discount: 0\n  effective-cost: 6\n",
        )
        self.assertRegex(boundary, r"raw-depth: 5\n\s+surcharge: 0\n\s+discount: 0\n\s+effective-cost: 5\n")
        self.assertIn('tokens: "make<int>(value);"\n', result.stdout)
        self.assertIn("body-header-is-lambda: true\n", result.stdout)
        self.assertRegex(result.stdout, r"raw-depth: 7\n\s+surcharge: 0\n\s+discount: 7\n\s+effective-cost: 0\n")
        self.assertRegex(result.stdout, r"raw-depth: 12\n\s+surcharge: 0\n\s+discount: 7\n\s+effective-cost: 5\n")

    def test_dump_prints_model_for_parse_error_tree(self) -> None:
        result = native_format(
            "--stdin",
            "--dump-syntax-tree",
            "--style",
            str(USERVER_FORMAT_CONFIG),
            input_text=read_fixture(ERROR_INPUT_FIXTURE),
        )

        self.assertEqual(1, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
        self.assertIn("parse failed", result.stderr)
        self.assertIn("kind: TranslationUnit\n", result.stdout)
        self.assertIn("- kind: Error\n", result.stdout)
        self.assertIn("- kind: Missing\n", result.stdout)

    def test_dump_uses_preprocessor_directive_tokens(self) -> None:
        result = native_format(
            "--stdin",
            "--dump-syntax-tree",
            input_text=(
                "#   if FOO\n"
                "int value;\n"
                "#   else\n"
                "int other;\n"
                "#   endif\n"
            ),
        )

        self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
        self.assertEqual("", result.stderr)
        self.assertIn("- kind: PreprocessorDirectiveIf\n", result.stdout)
        self.assertIn("- kind: PreprocessorDirectiveElse\n", result.stdout)
        self.assertIn("- kind: PreprocessorDirectiveEndif\n", result.stdout)

    def test_long_assignment_chain_formats_and_validates(self) -> None:
        targets = [f"flags[{index}]" for index in range(80)]
        source = "void Reset() { " + " = ".join(targets) + " = false; Use(flags[0]); }\n"
        expected = (
            "void Reset() {\n    "
            + " =\n        ".join(targets)
            + " = false;\n    Use(flags[0]);\n}\n"
        )
        result = native_format("--stdin", input_text=source, timeout=10)
        self.assertEqual(0, result.returncode, msg=result.stderr)
        self.assertEqual(expected, result.stdout)

    def test_large_argument_list_formats_and_validates(self) -> None:
        source = "void f() { Call(" + ", ".join("1" for _ in range(100_000)) + "); }\n"
        result = native_format("--stdin", input_text=source, timeout=30)
        self.assertEqual(0, result.returncode, msg=result.stderr)
        self.assertEqual(re.sub(r"\s+", "", source), re.sub(r"\s+", "", result.stdout))

    def test_call_argument_structure_is_independent_of_trailing_comma(self) -> None:
        calls = (
            "Invoke(value * factor)",
            "object.Invoke(value * factor)",
            "ns::Invoke<T>(value * factor)",
            "(GetCallable())(value * factor)",
            "Invoke(Other(value, ), value * factor)",
            'Invoke(PATH_PART PATH_PART "leaf")',
            "Invoke((Context * context), void (*)(int))",
            "Invoke(return value)",
            "Invoke(final->price(), override.member)",
            "Source request(dependencies, ns::Make<Request>(value), dependencies.extra.http_client, source_context)",
        )
        for call in calls:
            with self.subTest(call=call):
                trees = []
                outputs = []
                for expression in (call, call[:-1] + ",)"):
                    source = f"void Exercise() {{ {expression}; }}\n"
                    tree = native_format("--stdin", "--dump-syntax-tree", input_text=source)
                    formatted = native_format("--stdin", input_text=source)
                    self.assertEqual(0, tree.returncode, msg=tree.stderr)
                    self.assertEqual(0, formatted.returncode, msg=formatted.stderr)
                    trees.append(re.sub(r"\n\s+- kind: Comma(?=\n\s+- kind: RightParen)", "", tree.stdout))
                    outputs.append(formatted.stdout)
                self.assertEqual(trees[0], trees[1])
                self.assertIn(", );", outputs[1])
                self.assertEqual(outputs[0], outputs[1].replace(", );", ");"))

    def test_structured_macro_definitions_format_replacements(self) -> None:
        source = (
            "#define EMPTY_OBJECT\n"
            "#define STRUCTURED_OBJECT Foo(1,2)\n"
            "#define STRUCTURED_FUNCTION(first,second) (first+second)\n"
        )
        result = native_format("--stdin", input_text=source)

        self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
        self.assertEqual(
            "#define EMPTY_OBJECT\n"
            "#define STRUCTURED_OBJECT Foo(1, 2)\n"
            "#define STRUCTURED_FUNCTION(first, second) (first + second)\n",
            result.stdout,
        )

        build_dir = TEST_TEMP_ROOT
        build_dir.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="format_structured_macros_", dir=build_dir) as temp_dir:
            source_path = Path(temp_dir) / "sample.cpp"
            source_path.write_text(source, encoding="utf-8")

            dump = native_format("--dump-syntax-tree", str(source_path))

            self.assertEqual(0, dump.returncode, msg=f"stdout:\n{dump.stdout}\n\nstderr:\n{dump.stderr}")
            self.assertIn("- kind: MacroDefinition\n", dump.stdout)
            self.assertIn("- kind: MacroReplacementList\n", dump.stdout)
            self.assertNotIn("PreprocDef", dump.stdout)
            self.assertNotIn("PreprocFunctionDef", dump.stdout)
            self.assertNotIn("RawMacroReplacement", dump.stdout)

    def test_autoconfig_merges_suggestions_and_reparse_succeeds(self) -> None:
        with tempfile.TemporaryDirectory(dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            empty = root / "empty.yaml"
            empty.write_text("")
            target = root / ".cpp-format"
            original = "# Keep this comment\r\nColumnLimit: 88\r\nMacroCategories:\r\n  ExpressionPrefixMacros: # existing\r\n    - oldPrefix\r\n  ItemMacros:\r\n    - oldItem\r\n"
            target.write_bytes(original.encode())
            source = "void f() { customPrefix Error() << 42; customPrefix Error() << 43; }\n"
            result = native_format("--stdin", "--style", str(empty), "--auto-config", str(target), input_text=source)
            self.assertEqual(1, result.returncode, result.stderr)
            self.assertEqual("", result.stdout)
            saved = target.read_bytes().decode()
            self.assertEqual(original, saved.replace("    - customPrefix\r\n", ""))
            self.assertEqual(1, saved.count("- customPrefix"))
            self.assertIn("added 1 macro entries", result.stderr)
            self.assertTrue(result.stderr.splitlines()[-1].startswith("Tip: use --auto-config"))
            again = native_format("--stdin", "--style", str(empty), "--auto-config", str(target), input_text=source)
            self.assertEqual(1, again.returncode)
            self.assertEqual(saved, target.read_bytes().decode())
            fixed = native_format("--stdin", "--style", str(target), input_text=source)
            self.assertEqual(0, fixed.returncode, fixed.stderr)
            self.assertNotIn("Tip: use --auto-config", fixed.stderr)

    def test_autoconfig_aggregates_parallel_files_and_creates_config(self) -> None:
        with tempfile.TemporaryDirectory(dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            write_empty_ignore(root)
            empty = root / "empty.yaml"
            empty.write_text("")
            target = root / ".cpp-format"
            files = []
            for name in ("firstPrefix", "secondPrefix", "firstPrefix"):
                path = root / f"{len(files)}.cpp"
                path.write_text(f"void f() {{ {name} Error() << 42; }}\n")
                files.append(str(path))
            result = native_format("-n", "--concurrency", "2", "--style", str(empty), "--auto-config", str(target), *files)
            self.assertEqual(1, result.returncode, result.stderr)
            self.assertIn("added 2 macro entries", result.stderr)
            self.assertEqual(1, target.read_text().count("- firstPrefix"))
            fixed = native_format("--style", str(target), *files)
            self.assertEqual(0, fixed.returncode, fixed.stderr)

    def test_autoconfig_respects_inherited_entries_and_globs(self) -> None:
        with tempfile.TemporaryDirectory(dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            (root / ".cpp-format").write_text("MacroCategories:\n  ExpressionPrefixMacros:\n    - custom*\n")
            child = root / "child"
            child.mkdir()
            target = child / ".cpp-format"
            target.write_text("Inherit: Parent\n# preserved\n")
            empty = root / "empty.yaml"
            empty.write_text("")
            source = "void f() { customPrefix Error() << 42; }\n"
            before = target.read_bytes()
            result = native_format("--stdin", "--style", str(empty), "--auto-config", str(target), input_text=source)
            self.assertEqual(1, result.returncode, result.stderr)
            self.assertIn("added 0 macro entries", result.stderr)
            self.assertEqual(before, target.read_bytes())
            fixed = native_format("--stdin", "--style", str(target), input_text=source)
            self.assertEqual(0, fixed.returncode, fixed.stderr)

    def test_autoconfig_no_suggestions_and_write_failure(self) -> None:
        with tempfile.TemporaryDirectory(dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            empty = root / "empty.yaml"
            empty.write_text("")
            target = root / "missing" / ".cpp-format"
            clean = native_format("--stdin", "--style", str(empty), "--auto-config", str(target), input_text="int value;\n")
            self.assertEqual(0, clean.returncode, clean.stderr)
            self.assertFalse(target.exists())
            bad = native_format("--stdin", "--style", str(empty), "--auto-config", str(target), input_text="void f() { customPrefix Error() << 42; }\n")
            self.assertEqual(1, bad.returncode)
            self.assertIn("could not write formatter config", bad.stderr)
            self.assertTrue(bad.stderr.splitlines()[-1].startswith("Tip: use --auto-config"))
            target = root / ".cpp-format"
            target.write_text("ColumnLimit: invalid\n")
            before = target.read_bytes()
            bad = native_format("--stdin", "--style", str(empty), "--auto-config", str(target), input_text="void f() { customPrefix Error() << 42; }\n")
            self.assertEqual(1, bad.returncode)
            self.assertIn("invalid formatter config", bad.stderr)
            self.assertEqual(before, target.read_bytes())

    def test_autoconfig_error_reminder_excludes_formatting_differences(self) -> None:
        missing = native_format("--auto-config", validate=False)
        self.assertEqual(2, missing.returncode)
        self.assertIn("--auto-config requires a path", missing.stderr)
        self.assertNotIn("Tip: use --auto-config", missing.stderr)
        changed = native_format("--stdin", "-n", input_text="int    value;\n")
        self.assertEqual(1, changed.returncode)
        self.assertNotIn("Tip: use --auto-config", changed.stderr)

    def test_autoconfig_tip_requires_a_macro_suggestion(self) -> None:
        with tempfile.TemporaryDirectory(dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            write_empty_ignore(root)
            config = root / ".cpp-format"
            config.write_text("")
            for source, expected in (("int value = ;\n", False),
                                     ("void f() { customPrefix Error() << 42; }\n", True)):
                path = root / "input.cpp"
                path.write_text(source)
                for args in (("--stdin",), ("-n", str(path)),
                             ("--stdin", "--dump-syntax-tree"),
                             ("--dump-break-tree", str(path))):
                    with self.subTest(source=source, args=args):
                        result = native_format(*args, "--style", str(config), input_text=source, validate=False)
                        self.assertEqual(1, result.returncode, result.stderr)
                        self.assertEqual(expected, "Tip: use --auto-config" in result.stderr, result.stderr)
                        if expected:
                            self.assertTrue(result.stderr.splitlines()[-1].startswith("Tip: use --auto-config"))
            missing = native_format("-n", str(root / "missing.cpp"), "--style", str(config))
            self.assertNotEqual(0, missing.returncode)
            self.assertNotIn("Tip: use --auto-config", missing.stderr)
            config.write_text("ColumnLimit: invalid\n")
            invalid = native_format("--stdin", "--style", str(config), input_text="int value;\n")
            self.assertNotEqual(0, invalid.returncode)
            self.assertNotIn("Tip: use --auto-config", invalid.stderr)

    def test_autoconfig_suggestion_golden(self) -> None:
        source = read_fixture(Path("src/format_auto_config_input.cpp"))
        with tempfile.TemporaryDirectory(dir=TEST_TEMP_ROOT) as temp_dir:
            config = Path(temp_dir) / ".cpp-format"
            for mode in ((), ("--lint-only",)):
                with self.subTest(mode=mode):
                    config.write_text("Lint:\n  Naming:\n    Functions:\n      Kinds: Function\n" if mode else "")
                    result = native_format(
                        "--stdin", *mode, "--style", str(config), input_text=source, validate=not mode
                    )
                    self.assertEqual(1, result.returncode, result.stderr)
                    self.assertEqual("", result.stdout)
                    self.assertNotIn("near ERROR", result.stderr)
                    self.assertNotIn("diagnostic budget", result.stderr)
                    self.assertEqual(read_fixture(Path("src/format_auto_config_output.txt")), result.stderr)
            hints = re.findall(r"if '(.*?)' is a macro, consider adding it to MacroCategories\.(\w+)", result.stderr)
            entries = {}
            for macro, category in hints:
                entries.setdefault(category, set()).add(macro)
            self.assertEqual({
                "DeclarationModifierMacros", "StatementArgumentMacros", "NamespaceMacros",
                "ClassBeginMacros", "ClassEndMacros", "MethodDeclarationMacros", "IfHeaderMacros",
                "StatementPrefixMacros", "ExpressionPrefixMacros", "ExpressionContinuationMacros",
                "ItemSuffixMacros", "ItemMacros", "PreprocessorArgumentMacros", "TypeSpecifierMacros",
            }, set(entries))
            config.write_text("MacroCategories:\n" + "".join(
                f"  {category}:\n" + "".join(f"    - {macro}\n" for macro in sorted(macros))
                for category, macros in sorted(entries.items())
            ))
            fixed = native_format("--stdin", "--style", str(config), input_text=source)
            self.assertEqual(0, fixed.returncode, fixed.stderr)

    def test_macro_suggestions_find_multiline_declaration_headers(self) -> None:
        source = read_fixture(Path("src/format_auto_config_declaration_input.cpp"))
        expected = read_fixture(Path("src/format_auto_config_declaration_output.txt"))
        variants = {
            "golden": source,
            "separate_attribute": source.replace("[[nodiscard]] ", "[[nodiscard]]\n"),
            "after_type": source.replace("customAnnotation ns::Result", "ns::Result customAnnotation"),
            "template_return": source.replace("ns::Result", "ns::Result<Value>"),
            "member": "struct Reader {\n" + source + "};\n",
        }
        with tempfile.TemporaryDirectory(prefix="autoconfig_", dir=TEST_TEMP_ROOT) as temp_dir:
            config = Path(temp_dir) / ".cpp-format"
            for name, text in variants.items():
                for newline in ("\n", "\r\n"):
                    with self.subTest(case=name, newline=repr(newline)):
                        config.write_text("", encoding="utf-8")
                        input_text = text.replace("\n", newline)
                        result = native_format("--stdin", "--style", str(config), input_text=input_text)
                        self.assertEqual(1, result.returncode, result.stderr)
                        self.assertEqual("", result.stdout)
                        self.assertEqual(1, result.stderr.count("parse failed at"), result.stderr)
                        self.assertIn("if 'customAnnotation' is a macro, consider adding it to MacroCategories.DeclarationModifierMacros", result.stderr)
                        if name == "golden":
                            self.assertEqual(expected, result.stderr)
                        config.write_text("MacroCategories:\n  DeclarationModifierMacros:\n    - customAnnotation\n", encoding="utf-8")
                        fixed = native_format("--stdin", "--style", str(config), input_text=input_text)
                        self.assertEqual(0, fixed.returncode, fixed.stderr)
            config.write_text("", encoding="utf-8")
            invalid = source.replace("customAnnotation ", "").replace("const auto& value = input.value;", "int = value;")
            result = native_format("--stdin", "--style", str(config), input_text=invalid)
            self.assertEqual(1, result.returncode, result.stderr)
            self.assertIn("parse failed at 5:9", result.stderr)
            self.assertNotIn("is a macro", result.stderr)

    def test_macro_configuration_suggestions_for_documented_parse_failures(self) -> None:
        # Derive expectations from the documented roles, then rename every macro.
        # This keeps the diagnostic heuristics independent of fixture spellings.
        with tempfile.TemporaryDirectory(prefix="autoconfig_", dir=TEST_TEMP_ROOT) as temp_dir:
            config = Path(temp_dir) / ".cpp-format"
            config.write_text("MacroCategories: {}\n", encoding="utf-8")
            checked = 0
            for example in documentation_code_examples():
                if example.document.name != "macro.md" or not example.config:
                    continue
                roles = {}
                category = None
                for line in example.config.splitlines():
                    match = re.fullmatch(r"  (\w+Macros):", line)
                    if match:
                        category = match.group(1)
                    elif category and line.startswith("    - "):
                        roles[line[6:]] = category
                for line_ending in ("\n", "\r\n"):
                    for renamed in (False, True):
                        names = {name: f"customRole{index}" if renamed else name for index, name in enumerate(roles)}
                        source = example.source.replace("\r\n", "\n").replace("\n", line_ending)
                        for name, replacement in names.items():
                            source = re.sub(rf"\b{re.escape(name)}\b", replacement, source)
                        result = native_format("--stdin", "--style", str(config), input_text=source)
                        if result.returncode == 0:
                            self.assertNotIn("hint at", result.stderr)
                            continue  # Successful ambiguous syntax supplies no evidence of an error.
                        checked += 1
                        with self.subTest(line=example.fence_line, renamed=renamed, line_ending=repr(line_ending)):
                            hints = re.findall(r"if '(.*?)' is a macro, consider adding it to MacroCategories\.(\w+)", result.stderr)
                            self.assertTrue(hints, result.stderr)
                            expected = {names[name]: role for name, role in roles.items()}
                            for name, role in hints:
                                self.assertIn(name, expected, result.stderr)
                                # An expression prefix can also implement a standalone statement prefix.
                                acceptable = {expected[name]}
                                if expected[name] == "StatementPrefixMacros":
                                    acceptable.add("ExpressionPrefixMacros")
                                self.assertIn(role, acceptable, result.stderr)
                            for name in {name for name, _ in hints}:
                                self.assertEqual(len(re.findall(rf"\b{re.escape(name)}\b", re.sub(r"//[^\n]*", "", source))),
                                                 sum(hint == name for hint, _ in hints), result.stderr)
            self.assertGreaterEqual(checked, 18)

    def test_macro_suggestions_preserve_failure_and_exclude_variable_bindings(self) -> None:
        source = (
            "void Check() {\n"
            "    Message value;\n"
            "    customAnnotation value.Parse();\n"
            "    laterPrefix Error() << 42;\n"
            "    laterPrefix Error() << 43;\n"
            "}\n"
        )
        with tempfile.TemporaryDirectory(prefix="autoconfig_", dir=TEST_TEMP_ROOT) as temp_dir:
            config = Path(temp_dir) / ".cpp-format"
            config.write_text("MacroCategories: {}\n", encoding="utf-8")
            result = native_format("--stdin", "--style", str(config), input_text=source)
            self.assertEqual(1, result.returncode)
            self.assertEqual("", result.stdout)
            self.assertIn("if 'customAnnotation' is a macro, consider adding it to MacroCategories.StatementPrefixMacros list;", result.stderr)
            self.assertEqual(2, result.stderr.count("if 'laterPrefix' is a macro, consider adding it to MacroCategories.ExpressionPrefixMacros list;"))
            self.assertNotIn("if 'value'", result.stderr)
            config.write_text("MacroCategories:\n  StatementPrefixMacros:\n    - customAnnotation\n"
                              "  ExpressionPrefixMacros:\n    - laterPrefix\n", encoding="utf-8")
            fixed = native_format("--stdin", "--style", str(config), input_text=source)
            self.assertEqual(0, fixed.returncode, fixed.stderr)
            self.assertNotIn("hint at", fixed.stderr)

    def test_macro_suggestions_use_original_literals_and_ambiguous_declarations(self) -> None:
        source = (
            "void f() {\n"
            " customPrefix Error(Code::Bad, String{42});\n"
            ' customPrefix Error() << R"tag(Branch \' Can customPrefix)tag";\n'
            " auto c = u8'a'; auto n = 0xAB'CD;\n"
            "}\n"
        )
        with tempfile.TemporaryDirectory(prefix="autoconfig_", dir=TEST_TEMP_ROOT) as temp_dir:
            config = Path(temp_dir) / ".cpp-format"
            config.write_text("", encoding="utf-8")
            result = native_format("--stdin", "--style", str(config), input_text=source)
            self.assertEqual(1, result.returncode)
            hints = re.findall(r"if '(.*?)' is a macro, consider adding it to MacroCategories\.(\w+)", result.stderr)
            self.assertEqual([("customPrefix", "ExpressionPrefixMacros")] * 2, hints, result.stderr)

    def test_macro_suggestions_keep_independent_body_causes(self) -> None:
        source = (
            'namespace { void f() { prefix Error() << "bad"; } }\n'
            "wrapper(One) { defer { ::cleanup(); }; }\n"
            "wrapper(Two) { defer { ::cleanup(); }; }\n"
        )
        with tempfile.TemporaryDirectory(prefix="autoconfig_", dir=TEST_TEMP_ROOT) as temp_dir:
            config = Path(temp_dir) / ".cpp-format"
            config.write_text("", encoding="utf-8")
            result = native_format("--stdin", "--style", str(config), input_text=source)
            self.assertEqual(1, result.returncode)
            hints = re.findall(r"if '(.*?)' is a macro, consider adding it to MacroCategories\.(\w+)", result.stderr)
            self.assertEqual([("prefix", "ExpressionPrefixMacros"), ("defer", "StatementPrefixMacros"),
                              ("defer", "StatementPrefixMacros")], hints, result.stderr)

    def test_macro_suggestions_preserve_unresolved_syntax_errors(self) -> None:
        source = (
            "void Check() {\n"
            "    customScope { if (ready) Work(); };\n"
            "    int = value;\n"
            "}\n"
        )
        with tempfile.TemporaryDirectory(prefix="autoconfig_", dir=TEST_TEMP_ROOT) as temp_dir:
            config = Path(temp_dir) / ".cpp-format"
            for settings in ("", "MacroCategories:\n  StatementPrefixMacros:\n    - customScope\n"):
                with self.subTest(config=settings):
                    config.write_text(settings, encoding="utf-8")
                    result = native_format("--stdin", "--style", str(config), input_text=source)
                    self.assertEqual(1, result.returncode, result.stderr)
                    self.assertEqual("", result.stdout)
                    self.assertIn("parse failed at 3:9\n  |     int = value;\n  |         ^", result.stderr)
                    if not settings:
                        self.assertIn("hint at 2:5: if 'customScope' is a macro", result.stderr)
                    else:
                        self.assertNotIn("hint at", result.stderr)

    def test_macro_suggestions_use_local_complete_item_definition(self) -> None:
        source = "#define emit const auto log = Get();\nvoid f() {\n emit\n log << value;\n}\n"
        with tempfile.TemporaryDirectory(prefix="autoconfig_", dir=TEST_TEMP_ROOT) as temp_dir:
            config = Path(temp_dir) / ".cpp-format"
            config.write_text("", encoding="utf-8")
            result = native_format("--stdin", "--style", str(config), input_text=source)
            self.assertEqual(1, result.returncode)
            self.assertEqual(1, result.stderr.count("if 'emit' is a macro"), result.stderr)
            self.assertIn("MacroCategories.ItemMacros", result.stderr)
            self.assertNotIn("hint at 1:", result.stderr)
            config.write_text("MacroCategories:\n  ItemMacros:\n    - emit\n", encoding="utf-8")
            fixed = native_format("--stdin", "--style", str(config), input_text=source)
            self.assertEqual(0, fixed.returncode, fixed.stderr)

    def test_parse_error_source_pointer_line_endings_tabs_unicode_and_eof(self) -> None:
        for newline in ("\n", "\r\n", "\r"):
            source = newline.join(("void f() {", "\tint = value;", "}", ""))
            result = native_format("--stdin", input_text=source)
            self.assertEqual(1, result.returncode)
            self.assertIn("  | \tint = value;\n  | \t    ^", result.stderr)
            self.assertNotIn("hint at", result.stderr)
        result = native_format("--stdin", input_text="void f() { int café = ; }")
        self.assertEqual(1, result.returncode)
        self.assertIn("  | void f() { int café = ; }", result.stderr)
        result = native_format("--stdin", input_text="void f() {")
        self.assertEqual(1, result.returncode)
        self.assertIn("  | void f() {\n  |           ^", result.stderr)
        self.assertNotIn("hint at", result.stderr)

    def test_macro_corpus_parses_without_configuration(self) -> None:
        role_config = MACRO_ROLES_FORMAT_CONFIG.read_text(encoding="utf-8")
        configurations = {"empty": "MacroCategories: {}\n"}
        for category in re.findall(r"^  (\w+Macros):$", role_config, re.MULTILINE):
            configurations[f"without {category}"] = re.sub(
                rf"^  {category}:\n(?:    .*\n)*", "", role_config, flags=re.MULTILINE
            )
        TEST_TEMP_ROOT.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="unconfigured_macros_", dir=TEST_TEMP_ROOT) as temp_dir:
            config = Path(temp_dir) / ".cpp-format"
            for name, settings in configurations.items():
                config.write_text(settings, encoding="utf-8")
                for fixture in (UNCONFIGURED_MACROS_INPUT_FIXTURE, UNCONFIGURED_MACROS_OUTPUT_FIXTURE):
                    with self.subTest(configuration=name, fixture=fixture):
                        result = native_format(
                            "--stdin", "--dump-syntax-tree", "--style", str(config), input_text=read_fixture(fixture)
                        )
                        self.assertEqual(0, result.returncode, msg=result.stderr)

    def test_macro_replacements_choose_structured_or_raw_in_one_parse(self) -> None:
        cases = (
            ("#define VALUE (1+2)\n", False),
            ("#define JOIN(a,b) a ## b\n", False),
            ("#define CALL(x)++(x)\n", False),
            ("#define NS namespace outer { namespace inner { int value; } }\n", False),
            ("#define TYPE unsigned long\n", False),
            ("#define METHOD(x) obj.template Method(x)\n", False),
            ("#define DEEP(x) " + " + ".join(["obj.template Method(x)"] * 100) + "\n", False),
            ("#define OPEN namespace outer {\n", True),
            ("#define CLOSE }\n", True),
            ("#define SUFFIX(x) : member(x),\n", True),
            ("#define CALL(x)) ++(x)\n", True),
        )
        for source, raw in cases:
            with self.subTest(source=source):
                dump = native_format("--stdin", "--dump-syntax-tree", input_text=source)
                self.assertEqual(0, dump.returncode, msg=dump.stderr)
                self.assertEqual(raw, "RawMacroReplacement" in dump.stdout)
                formatted = native_format("--stdin", input_text=source)
                self.assertEqual(0, formatted.returncode, msg=formatted.stderr)

    def test_macro_choices_resolve_before_following_definitions(self) -> None:
        source = "".join(f"#define LOOP_{index}() do {{}} while(false)\n" for index in range(100))
        dump = native_format("--stdin", "--dump-syntax-tree", input_text=source)
        self.assertEqual(0, dump.returncode, msg=dump.stderr)
        self.assertNotIn("RawMacroReplacement", dump.stdout)

    def test_macro_definition_boundaries_preserve_surrounding_layout(self) -> None:
        source = (
            "#define CASE(value) case value: return value;\n"
            "// after the definition\n"
            "int after=1;\n"
            "void Check(int value){switch(value){case 1:\n"
            "#define INNER_CASE(value) case value: return;\n"
            "Use();break;case 2:break;}}\n"
            "#define MEMBERS struct Type {\\\nATTR(x)\\\nint value;\\\n}\n"
            "#define RAW ) \\\n\n"
            "int last=2;\n"
        )
        result = native_format("--stdin", input_text=source)
        self.assertEqual(0, result.returncode, msg=result.stderr)
        self.assertIn("\n// after the definition\nint after = 1;\n", result.stdout)
        self.assertIn("\n            Use();\n            break;\n        case 2:", result.stdout)
        self.assertIn("\n#define RAW )\nint last = 2;\n", result.stdout)
        dump = native_format("--stdin", "--dump-syntax-tree", input_text=result.stdout)
        self.assertEqual(0, dump.returncode, msg=dump.stderr)
        self.assertEqual(1, dump.stdout.count("- kind: RawMacroReplacement\n"))

    def test_raw_macro_fallback_preserves_continuations_and_surrounding_syntax(self) -> None:
        source = (
            "#define OPEN(name) namespace name {\n"
            "int values[]={1,\n"
            "#define MEMBER(name) \\\n"
            "        : name,          \\\n"
            "            other,\n"
            "2};\n"
            "#define CLOSE }\n"
            "int after=3;\n"
        )
        result = native_format("--stdin", input_text=source)
        self.assertEqual(0, result.returncode, msg=result.stderr)
        self.assertIn("#define MEMBER(name) \\\n    : name,          \\\n        other,\n", result.stdout)
        self.assertIn("int after = 3;\n", result.stdout)
        invalid = native_format("--stdin", input_text=source + "int broken = ;\n")
        self.assertNotEqual(0, invalid.returncode)
        self.assertIn("parse failed", invalid.stderr)

    def test_raw_macro_fallback_preserves_literal_contents(self) -> None:
        cases = (
            '#define RAW ) R"tag(a "  // literal\n       nested\n end)tag"\n',
            '#define RAW(x)) u8R"tag(a  " b)tag"\n',
            '#define RAW ) 0xAB\'CD R"tag(a  " // literal)tag"\n',
            '#define RAW ) "first\\\nsecond"\n',
            "#define RAW ) U'\\\nx'\n",
        )
        for source in cases:
            with self.subTest(source=source):
                result = native_format("--stdin", input_text=source + "int after=1;\n")
                self.assertEqual(0, result.returncode, msg=result.stderr)
                self.assertTrue(result.stdout.startswith(source), msg=result.stdout)
                self.assertTrue(result.stdout.endswith("int after = 1;\n"), msg=result.stdout)
        for suffix in ('"unterminated', "'unterminated", 'R"tag(unterminated', '/* unterminated'):
            with self.subTest(suffix=suffix):
                result = native_format("--stdin", input_text="#define RAW ) " + suffix)
                self.assertNotEqual(0, result.returncode)
                self.assertIn("parse failed", result.stderr)

    def test_raw_macro_fallback_does_not_classify_uses(self) -> None:
        source = "#define RAW_ONLY do {\nvoid Run() { RAW_ONLY }\n"
        failed = native_format("--stdin", input_text=source)
        self.assertNotEqual(0, failed.returncode)
        self.assertIn("parse failed", failed.stderr)
        with tempfile.TemporaryDirectory(prefix="format_macro_use_", dir=TEST_TEMP_ROOT) as temp_dir:
            config = Path(temp_dir) / ".cpp-format"
            config.write_text("MacroCategories:\n  ItemMacros:\n    - RAW_ONLY\n", encoding="utf-8")
            formatted = native_format("--stdin", "--style", str(config), input_text=source)
            self.assertEqual(0, formatted.returncode, msg=formatted.stderr)

    def test_nested_list_search_reuses_alternatives(self) -> None:
        depth = 12
        source = "auto value = " + "Value{.first = 1, .second = " * depth + "Leaf{2, 3}" + "}" * depth + ";\n"
        formatted = native_format("--stdin", input_text=source, timeout=10)

        self.assertEqual(0, formatted.returncode, msg=formatted.stderr)
        self.assert_no_unsupported_placement_warnings(formatted)
        compact_source = re.sub(r"\s+", "", source)
        compact_formatted = re.sub(r",(?=})", "", re.sub(r"\s+", "", formatted.stdout))
        self.assertEqual(compact_source, compact_formatted)
        self.assertIn("\n    .first = 1,\n", formatted.stdout)
        self.assertIn("Value{.first = 1, .second = Leaf{2, 3}}", formatted.stdout)
        self.assertLessEqual(max(map(len, formatted.stdout.splitlines())), 120)

        idempotent = native_format("--stdin", "--dry-run", input_text=formatted.stdout, timeout=10)
        self.assertEqual(0, idempotent.returncode, msg=idempotent.stderr)

    def test_parse_error_rejects_stdout_formatting(self) -> None:
        for validate in (False, True):
            with self.subTest(validate=validate):
                result = native_format("--stdin", input_text="int main( { return 1; }\n", validate=validate)
                self.assertEqual(1, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
                self.assertEqual("", result.stdout)
                self.assertIn("parse failed", result.stderr)
                self.assertNotIn("tree-sitter", result.stderr)

    def test_parse_error_does_not_write_in_place_batch(self) -> None:
        build_dir = TEST_TEMP_ROOT
        build_dir.mkdir(exist_ok=True)

        with tempfile.TemporaryDirectory(prefix="format_parse_error_", dir=build_dir) as temp_dir:
            root = Path(temp_dir)
            shutil.copyfile(STRICTFMT_ROOT / ".cpp-format", root / ".cpp-format")
            write_empty_ignore(root)
            valid = root / "valid.cpp"
            invalid = root / "invalid.cpp"
            valid.write_text("int main(){return 1;}\n", encoding="utf-8")
            invalid.write_text("int main( { return 1; }\n", encoding="utf-8")

            result = native_format("-i", str(valid), str(invalid), cwd=root)

            self.assertEqual(1, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
            self.assertEqual("int main(){return 1;}\n", valid.read_text(encoding="utf-8").replace("\r\n", "\n"))
            self.assertIn("parse failed", result.stderr)
            self.assertNotIn("tree-sitter", result.stderr)
            self.assertIn("failed formatting", result.stdout)

    def test_colon_list_style_config_inherits_and_overrides(self) -> None:
        TEST_TEMP_ROOT.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="format_colon_lists_", dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            nested = root / "nested"
            nested.mkdir()
            (root / ".cpp-format").write_text("ColonListStyle: ForceBeforeComma\nColumnLimit: 20\n", encoding="utf-8")
            child_style = nested / ".cpp-format"
            source = "T::T():First(1),Second(2){}\n"
            for setting, expected in (
                ("", "T::T()\n    : First(1)\n    , Second(2) {}\n"),
                ("ColonListStyle: Default\n", "T::T() :\n    First(1),\n    Second(2) {}\n"),
            ):
                with self.subTest(setting=setting):
                    child_style.write_text("Inherit: Parent\n" + setting, encoding="utf-8")
                    result = native_format("--stdin", "--style", str(child_style), cwd=root, input_text=source)
                    self.assertEqual(0, result.returncode, msg=result.stderr)
                    self.assertEqual(expected, result.stdout)

    def test_colon_list_style_rejects_invalid_values(self) -> None:
        TEST_TEMP_ROOT.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="format_colon_lists_", dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            style = root / ".cpp-format"
            for value in ("", "true", "Auto", "BeforeComma", "AfterComma"):
                with self.subTest(value=value):
                    style.write_text(f"ColonListStyle: {value}\n", encoding="utf-8")
                    result = native_format("--stdin", "--style", str(style), cwd=root, input_text="void Run();\n")
                    self.assertNotEqual(0, result.returncode)
                    self.assertEqual("", result.stdout)
                    self.assertIn("ColonListStyle must be Default or ForceBeforeComma", result.stderr)

    def test_list_colon_spacing_config_inherits_and_overrides(self) -> None:
        TEST_TEMP_ROOT.mkdir(exist_ok=True)
        source = read_fixture(Path("src/format_tight_colons_input.cpp"))
        expected = read_fixture(Path("src/format_tight_colons_output.cpp"))
        config = (TEST_ROOT / ".cpp-format-tight-colons").read_text(encoding="utf-8")
        with tempfile.TemporaryDirectory(prefix="format_colon_spacing_", dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            nested = root / "nested"
            nested.mkdir()
            parent_style = root / ".cpp-format"
            parent_style.write_text(config, encoding="utf-8")
            child_style = nested / ".cpp-format"
            default_style = root / "default.yaml"
            default_style.write_text(config.replace("SpaceBeforeListColon: false\n", ""), encoding="utf-8")
            default = native_format("--stdin", "--style", str(default_style), cwd=root, input_text=source)
            self.assertEqual(0, default.returncode, msg=default.stderr)
            self.assertNotEqual(expected, default.stdout)
            for inherit in ("Parent", "../.cpp-format"):
                for setting, output in (
                    ("", expected),
                    ("SpaceBeforeListColon: true\n", default.stdout),
                    ("SpaceBeforeListColon: 'false'\n", expected),
                ):
                    with self.subTest(inherit=inherit, setting=setting):
                        child_style.write_text(f"Inherit: {inherit}\n" + setting, encoding="utf-8")
                        for args in (("--style", str(child_style)), ()):
                            result = native_format("--stdin", *args, cwd=nested, input_text=source)
                            self.assertEqual(0, result.returncode, msg=result.stderr)
                            self.assertEqual(output, result.stdout)
            parent_style.write_text(config.replace(": false", ": true"), encoding="utf-8")
            child_style.write_text("Inherit: Parent\nSpaceBeforeListColon: false\n", encoding="utf-8")
            result = native_format("--stdin", cwd=nested, input_text=source)
            self.assertEqual(0, result.returncode, msg=result.stderr)
            self.assertEqual(expected, result.stdout)

    def test_list_colon_spacing_rejects_invalid_values(self) -> None:
        TEST_TEMP_ROOT.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="format_colon_spacing_", dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            style = root / ".cpp-format"
            for value in ("", "0", "sometimes"):
                with self.subTest(value=value):
                    style.write_text(f"SpaceBeforeListColon: {value}\n", encoding="utf-8")
                    result = native_format("--stdin", "--style", str(style), cwd=root, input_text="void Run();\n")
                    self.assertNotEqual(0, result.returncode)
                    self.assertEqual("", result.stdout)
                    self.assertIn("SpaceBeforeListColon must be true or false", result.stderr)

    def test_compact_function_bodies_config_inherits_and_overrides(self) -> None:
        TEST_TEMP_ROOT.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="format_function_bodies_", dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            nested = root / "nested"
            nested.mkdir()
            (root / ".cpp-format").write_text("CompactFunctionBodies: false\n", encoding="utf-8")
            child_style = nested / ".cpp-format"
            source = "int Value(){return 1;}\n"
            for setting, expected in (
                ("", "int Value() {\n    return 1;\n}\n"),
                ("CompactFunctionBodies: true\n", "int Value() { return 1; }\n"),
            ):
                with self.subTest(setting=setting):
                    child_style.write_text("Inherit: Parent\n" + setting, encoding="utf-8")
                    result = native_format("--stdin", "--style", str(child_style), cwd=root, input_text=source)
                    self.assertEqual(0, result.returncode, msg=result.stderr)
                    self.assertEqual(expected, result.stdout)

    def test_compact_function_bodies_rejects_invalid_values(self) -> None:
        TEST_TEMP_ROOT.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="format_function_bodies_", dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            style = root / ".cpp-format"
            for value in ("", "0", "sometimes"):
                with self.subTest(value=value):
                    style.write_text(f"CompactFunctionBodies: {value}\n", encoding="utf-8")
                    result = native_format("--stdin", "--style", str(style), cwd=root, input_text="void Run();\n")
                    self.assertNotEqual(0, result.returncode)
                    self.assertEqual("", result.stdout)
                    self.assertIn("CompactFunctionBodies must be true or false", result.stderr)

    def test_packed_split_parameters_config_inherits_and_overrides(self) -> None:
        TEST_TEMP_ROOT.mkdir(exist_ok=True)
        source = (TEST_ROOT / "src/format_unpacked_parameters_input.cpp").read_text(encoding="utf-8")
        expected = (TEST_ROOT / "src/format_unpacked_parameters_output.cpp").read_text(encoding="utf-8")
        config = (TEST_ROOT / ".cpp-format-unpacked-parameters").read_text(encoding="utf-8")
        with tempfile.TemporaryDirectory(prefix="format_parameter_packing_", dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            nested = root / "nested"
            nested.mkdir()
            parent_style = root / ".cpp-format"
            parent_style.write_text(config, encoding="utf-8")
            child_style = nested / ".cpp-format"
            default_style = root / "default.yaml"
            default_style.write_text(config.replace("PackedSplit:\n  Parameters: false\n", ""), encoding="utf-8")
            default = native_format("--stdin", "--style", str(default_style), cwd=root, input_text=source)
            self.assertEqual(0, default.returncode, msg=default.stderr)
            self.assertNotEqual(expected, default.stdout)
            for inherit in ("Parent", "../.cpp-format"):
                for setting, output in (
                    ("", expected),
                    ("PackedSplit:\n", expected),
                    ("PackedSplit:\n  Parameters: true\n", default.stdout),
                    ("PackedSplit:\n  Parameters: 'false'\n", expected),
                ):
                    with self.subTest(inherit=inherit, setting=setting):
                        child_style.write_text(f"Inherit: {inherit}\n" + setting, encoding="utf-8")
                        for args in (("--style", str(child_style)), ()):
                            result = native_format("--stdin", *args, cwd=nested, input_text=source)
                            self.assertEqual(0, result.returncode, msg=result.stderr)
                            self.assertEqual(output, result.stdout)
            parent_style.write_text(config.replace("Parameters: false", "Parameters: true"), encoding="utf-8")
            child_style.write_text("Inherit: Parent\nPackedSplit:\n  Parameters: false\n", encoding="utf-8")
            result = native_format("--stdin", cwd=nested, input_text=source)
            self.assertEqual(0, result.returncode, msg=result.stderr)
            self.assertEqual(expected, result.stdout)

    def test_packed_split_parameters_rejects_invalid_values(self) -> None:
        TEST_TEMP_ROOT.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="format_parameter_packing_", dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            style = root / ".cpp-format"
            for value in ("", "0", "sometimes"):
                with self.subTest(value=value):
                    style.write_text(f"PackedSplit:\n  Parameters: {value}\n", encoding="utf-8")
                    result = native_format("--stdin", "--style", str(style), cwd=root, input_text="void Run();\n")
                    self.assertNotEqual(0, result.returncode)
                    self.assertEqual("", result.stdout)
                    self.assertIn("PackedSplit.Parameters must be true or false", result.stderr)
            style.write_text("PackedSplit: false\n", encoding="utf-8")
            result = native_format("--stdin", "--style", str(style), cwd=root, input_text="void Run();\n")
            self.assertNotEqual(0, result.returncode)
            self.assertEqual("", result.stdout)
            self.assertIn("PackedSplit requires a map", result.stderr)

    def test_trailing_comment_spacing_config_inherits_and_overrides(self) -> None:
        TEST_TEMP_ROOT.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="format_comment_spacing_", dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            nested = root / "nested"
            nested.mkdir()
            (root / ".cpp-format").write_text("SpacesBeforeTrailingComments: 1\n", encoding="utf-8")
            child_style = nested / ".cpp-format"
            source = "void Run(); // note\n"
            for setting, spaces in (("", 1), ("SpacesBeforeTrailingComments: 3\n", 3)):
                with self.subTest(setting=setting):
                    child_style.write_text("Inherit: Parent\n" + setting, encoding="utf-8")
                    result = native_format("--stdin", "--style", str(child_style), cwd=root, input_text=source)
                    self.assertEqual(0, result.returncode, msg=result.stderr)
                    self.assertEqual("void Run();" + " " * spaces + "// note\n", result.stdout)

    def test_trailing_comment_spacing_rejects_invalid_values(self) -> None:
        TEST_TEMP_ROOT.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="format_comment_spacing_", dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            style = root / ".cpp-format"
            for value, error in (("0", "positive"), ("-1", "positive"), ("many", "an integer")):
                with self.subTest(value=value):
                    style.write_text(f"SpacesBeforeTrailingComments: {value}\n", encoding="utf-8")
                    result = native_format("--stdin", "--style", str(style), cwd=root, input_text="void Run();\n")
                    self.assertNotEqual(0, result.returncode)
                    self.assertEqual("", result.stdout)
                    self.assertIn(f"SpacesBeforeTrailingComments must be {error}", result.stderr)

    def test_explicit_style_file_and_upward_discovery(self) -> None:
        build_dir = TEST_TEMP_ROOT
        build_dir.mkdir(exist_ok=True)

        with tempfile.TemporaryDirectory(prefix="format_style_", dir=build_dir) as temp_dir:
            root = Path(temp_dir)
            nested = root / "a" / "b"
            nested.mkdir(parents=True)
            shutil.copyfile(STRICTFMT_ROOT / ".cpp-format", root / ".cpp-format")
            write_empty_ignore(root)
            source = nested / "sample.cpp"
            source.write_text("int main(){return 1;}\n", encoding="utf-8")

            discovered = native_format("--dry-run", str(source), cwd=nested)
            explicit = native_format("--style", str(root / ".cpp-format"), "--dry-run", str(source), cwd=nested)

            self.assertEqual(1, discovered.returncode, msg=f"stdout:\n{discovered.stdout}\n\nstderr:\n{discovered.stderr}")
            self.assertIn("Formatting is required", discovered.stdout)
            self.assertEqual(1, explicit.returncode, msg=f"stdout:\n{explicit.stdout}\n\nstderr:\n{explicit.stderr}")
            self.assertIn("Formatting is required", explicit.stdout)

    def test_style_file_inherits_parent_config_and_overrides_include_categories(self) -> None:
        build_dir = TEST_TEMP_ROOT
        build_dir.mkdir(exist_ok=True)

        with tempfile.TemporaryDirectory(prefix="format_style_inherit_", dir=build_dir) as temp_dir:
            root = Path(temp_dir)
            nested = root / "a" / "b"
            nested.mkdir(parents=True)
            write_empty_ignore(root)
            (root / ".cpp-format").write_text(
                "---\n"
                "IndentWidth: 2\n"
                "IncludeCategories:\n"
                "  - Regex: '^<.*>$'\n"
                "    Priority: 1\n"
                "  - Regex: '^\".*\"$'\n"
                "    Priority: 2\n",
                encoding="utf-8",
            )
            source = nested / "sample.cpp"
            source.write_text('#include "b.h"\n#include <a>\n\nint main(){return 1;}\n', encoding="utf-8")

            (nested / ".cpp-format").write_text("---\nInherit: Parent\nColumnLimit: 80\n", encoding="utf-8")
            inherited = native_format(str(source), cwd=nested)

            self.assertEqual(0, inherited.returncode, msg=f"stdout:\n{inherited.stdout}\n\nstderr:\n{inherited.stderr}")
            self.assertEqual(
                '#include <a>\n'
                "\n"
                '#include "b.h"\n'
                "\n"
                "int main() { return 1; }\n",
                inherited.stdout,
            )

            (nested / ".cpp-format").write_text(
                "---\n"
                "Inherit: Parent\n"
                "IndentWidth: 4\n"
                "IncludeCategories:\n"
                "  - Regex: '^\".*\"$'\n"
                "    Priority: 1\n"
                "  - Regex: '^<.*>$'\n"
                "    Priority: 2\n",
                encoding="utf-8",
            )
            overridden = native_format("--style", str(nested / ".cpp-format"), str(source), cwd=root)

            self.assertEqual(0, overridden.returncode, msg=f"stdout:\n{overridden.stdout}\n\nstderr:\n{overridden.stderr}")
            self.assertEqual(
                '#include "b.h"\n'
                "\n"
                "#include <a>\n"
                "\n"
                "int main() { return 1; }\n",
                overridden.stdout,
            )

    def test_style_file_inherits_explicit_paths_recursively(self) -> None:
        with tempfile.TemporaryDirectory(prefix="format_style_paths_", dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            shared = root / "shared"
            profiles = shared / "profiles"
            project = root / "project"
            unrelated = root / "unrelated"
            for directory in [profiles, project, unrelated]:
                directory.mkdir(parents=True)
            write_empty_ignore(root)
            (shared / ".cpp-format").write_text(
                "IndentWidth: 2\nCompactFunctionBodies: false\n"
                "MacroCategories:\n  ExpressionPrefixMacros:\n    - basePrefix\n",
                encoding="utf-8",
            )
            profile_text = (
                "Inherit: Parent\nIndentWidth: 6\n"
                "MacroCategories:\n  ExpressionPrefixMacros:\n    - profilePrefix\n"
            )
            profile = profiles / "base.yaml"
            profile.write_text(profile_text, encoding="utf-8")
            (profiles / "shared # style.yaml").write_text(profile_text, encoding="utf-8")
            (project / "Parent").write_text('Inherit: "' + profile.as_posix() + '"\n', encoding="utf-8")
            (unrelated / ".cpp-format").write_text("IndentWidth: 8\n", encoding="utf-8")
            config = project / ".cpp-format"
            source = project / "sample.cpp"
            source_text = "void f(){basePrefix Error();profilePrefix Error();localPrefix Error();}\n"
            source.write_text(source_text, encoding="utf-8")
            flat = root / "flat.yaml"
            flat.write_text(
                "IndentWidth: 3\nCompactFunctionBodies: false\n"
                "MacroCategories:\n  ExpressionPrefixMacros:\n"
                "    - basePrefix\n    - profilePrefix\n    - localPrefix\n",
                encoding="utf-8",
            )
            expected = native_format("--style", str(flat), str(source))
            self.assertEqual(0, expected.returncode, expected.stderr)
            self.assertIn("\n   basePrefix Error();", expected.stdout)

            for reference in [
                "../shared/profiles/base.yaml",
                "'../shared/profiles/base.yaml'",
                '"../shared/profiles/shared # style.yaml"',
                '"' + profile.as_posix() + '"',
                r"..\shared\profiles\base.yaml",
                "./Parent",
            ]:
                config.write_text(
                    f"Inherit: {reference} # shared settings\nIndentWidth: 3\n"
                    "MacroCategories:\n  ExpressionPrefixMacros:\n    - localPrefix\n",
                    encoding="utf-8",
                )
                for args, input_text in [
                    ([str(source)], None),
                    (["--stdin", "--stdin-filename", str(source)], source_text),
                    (["--style", str(config), "--stdin", "--stdin-filename",
                      str(unrelated / "sample.cpp")], source_text),
                ]:
                    with self.subTest(reference=reference, args=args):
                        result = native_format(*args, cwd=unrelated, input_text=input_text)
                        self.assertEqual(0, result.returncode, result.stderr)
                        self.assertEqual(expected.stdout, result.stdout)
            self.assertEqual(source_text, source.read_text(encoding="utf-8"))

    def test_style_file_rejects_invalid_explicit_inheritance(self) -> None:
        with tempfile.TemporaryDirectory(prefix="format_style_invalid_", dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            project = root / "project"
            nested = project / "nested"
            nested.mkdir(parents=True)
            write_empty_ignore(root)
            (root / ".cpp-format").write_text("IndentWidth: 2\n", encoding="utf-8")
            (nested / ".cpp-format").write_text("Inherit: Parent\n", encoding="utf-8")
            config = project / ".cpp-format"
            source = project / "sample.cpp"
            source_text = "int   value;\n"
            source.write_text(source_text, encoding="utf-8")
            for reference, peer, diagnostic in [
                ("missing.yaml", "", "could not read formatter config"),
                (".", "", "could not read formatter config"),
                ("", "", "Inherit must be Parent or a non-empty config path"),
                ("''", "", "Inherit must be Parent or a non-empty config path"),
                ('""', "", "Inherit must be Parent or a non-empty config path"),
                ("peer.yaml", "IndentWidth: invalid\n", "IndentWidth must be an integer"),
                ("./nested/../.cpp-format", "", "formatter config inheritance cycle"),
                ("peer.yaml", "Inherit: .cpp-format\n", "formatter config inheritance cycle"),
                ("nested/.cpp-format", "", "formatter config inheritance cycle"),
            ]:
                with self.subTest(reference=reference, peer=peer):
                    config.write_text(f"Inherit: {reference}\n", encoding="utf-8")
                    (project / "peer.yaml").write_text(peer, encoding="utf-8")
                    result = native_format("--style", str(config), "-i", str(source), timeout=5)
                    self.assertEqual(2, result.returncode, result.stderr)
                    self.assertIn(diagnostic, result.stderr)
                    self.assertEqual(source_text, source.read_text(encoding="utf-8"))

    def test_style_file_merges_stream_configuration_methods_with_parent(self) -> None:
        build_dir = TEST_TEMP_ROOT
        build_dir.mkdir(exist_ok=True)

        with tempfile.TemporaryDirectory(prefix="format_stream_config_inherit_", dir=build_dir) as temp_dir:
            root = Path(temp_dir)
            nested = root / "nested"
            nested.mkdir()
            write_empty_ignore(root)
            (root / ".cpp-format").write_text(
                "---\n"
                "ColumnLimit: 42\n"
                "StreamShift:\n"
                "  ConfigurationMethods:\n"
                "    - PARENT_MANIPULATOR\n"
                "    - SHARED_MANIPULATOR\n",
                encoding="utf-8",
            )
            (nested / ".cpp-format").write_text(
                "---\n"
                "Inherit: Parent\n"
                "StreamShift:\n"
                "  ConfigurationMethods:\n"
                "    - CHILD_MANIPULATOR\n"
                "    - SHARED_MANIPULATOR\n",
                encoding="utf-8",
            )
            source = nested / "sample.cpp"
            source.write_text(
                "void Print(){\n"
                'output<<"parent="<<PARENT_MANIPULATOR<<parentValue'
                '<<", child="<<CHILD_MANIPULATOR<<childValue;\n'
                "}\n",
                encoding="utf-8",
            )

            result = native_format(str(source), cwd=nested)

            self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
            self.assertEqual(
                "void Print() {\n"
                "    output\n"
                '        << "parent="\n'
                "        << PARENT_MANIPULATOR << parentValue\n"
                '        << ", child="\n'
                "        << CHILD_MANIPULATOR << childValue;\n"
                "}\n",
                result.stdout,
            )

    def test_builder_profiles_merge_with_parent(self) -> None:
        TEST_TEMP_ROOT.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="format_builder_inherit_", dir=TEST_TEMP_ROOT) as temp_dir:
            root = Path(temp_dir)
            nested = root / "nested"
            nested.mkdir()
            (root / ".cpp-format").write_text(
                "BuilderChains:\n"
                "  Shared:\n"
                "    EntryCalls:\n      - Build\n"
                "    Scopes:\n      - Open: Outer\n        Close: End\n",
                encoding="utf-8",
            )
            config = nested / ".cpp-format"
            config.write_text(
                "Inherit: Parent\n"
                "BuilderChains:\n"
                "  Shared:\n"
                "    EntryCalls:\n      - Make\n      - Build\n"
                "    Scopes:\n      - Open: Outer\n        Close: End\n"
                "      - Open: Inner\n        Close: EndInner\n"
                "    BindToNext:\n      - Key\n",
                encoding="utf-8",
            )
            result = native_format(
                "--stdin", "--style", str(config),
                input_text='auto a=Make().Outer().Key("x").Inner().Value(1).EndInner().End();\n'
                'auto b=Build().Outer().Value(2).End();\n',
            )
            self.assertEqual(0, result.returncode, msg=result.stderr)
            self.assertEqual(
                'auto a = Make()\n'
                '    .Outer()\n'
                '        .Key("x").Inner()\n'
                '            .Value(1)\n'
                '        .EndInner()\n'
                '    .End();\n\n'
                'auto b = Build()\n'
                '    .Outer()\n'
                '        .Value(2)\n'
                '    .End();\n', result.stdout,
            )

    def test_invalid_builder_roles_are_rejected(self) -> None:
        cases = [
            ("BuilderChains:\n  Test:\n    BindToNext:\n      - Item\n", "requires EntryCalls"),
            ("BuilderChains:\n  Test:\n    EntryCalls:\n      - Make\n"
             "    Scopes:\n      - Open: Begin\n", "require Open and Close"),
            ("BuilderChains:\n  Test:\n    EntryCalls:\n      - Make\n"
             "    Scopes:\n      - Open: Begin\n        Close: End\n"
             "      - Open: Begin\n        Close: Finish\n", "multiple closing methods"),
            ("BuilderChains:\n  Test:\n    EntryCalls:\n      - Make\n"
             "    Scopes:\n      - Open: Begin\n        Close: End\n"
             "    BindToNext:\n      - Begin\n", "has a scope role"),
            ("BuilderChains:\n  One:\n    EntryCalls:\n      - Make\n"
             "  Two:\n    EntryCalls:\n      - Make\n", "shared by multiple profiles"),
        ]
        TEST_TEMP_ROOT.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="format_builder_invalid_", dir=TEST_TEMP_ROOT) as temp_dir:
            config = Path(temp_dir) / ".cpp-format"
            for text, diagnostic in cases:
                with self.subTest(diagnostic=diagnostic):
                    config.write_text(text, encoding="utf-8")
                    result = native_format("--stdin", "--style", str(config), input_text="int value;\n")
                    self.assertNotEqual(0, result.returncode)
                    self.assertIn(diagnostic, result.stderr)

    def test_style_file_merges_every_macro_category_with_parent(self) -> None:
        build_dir = TEST_TEMP_ROOT
        build_dir.mkdir(exist_ok=True)

        with tempfile.TemporaryDirectory(prefix="format_macro_category_inherit_", dir=build_dir) as temp_dir:
            root = Path(temp_dir)
            nested = root / "nested"
            nested.mkdir()
            write_empty_ignore(root)
            (root / ".cpp-format").write_text(
                "---\n"
                "MacroCategories:\n"
                "  ExpressionContinuationMacros:\n"
                "    - PARENT_CONTINUATION\n"
                "  DeclarationModifierMacros:\n"
                "    - PARENT_PREFIX\n"
                "  StatementPrefixMacros:\n"
                "    - PARENT_STATEMENT_PREFIX\n"
                "  MethodDeclarationMacros:\n"
                "    - PARENT_METHOD\n"
                "    - SHARED_METHOD\n"
                "  ItemMacros:\n"
                "    - PARENT_SEMILESS\n"
                "  ItemSuffixMacros:\n"
                "    - PARENT_SUFFIX\n"
                "  StatementArgumentMacros:\n"
                "    - PARENT_STATEMENT\n"
                "  TypeSpecifierMacros:\n"
                "    - PARENT_TYPE\n"
                "  PreprocessorArgumentMacros:\n"
                "    - PARENT_PP\n"
                "  ClassBeginMacros:\n"
                "    - PARENT_CLASS_BEGIN\n"
                "  ClassEndMacros:\n"
                "    - PARENT_CLASS_END\n",
                encoding="utf-8",
            )
            (nested / ".cpp-format").write_text(
                "---\n"
                "Inherit: Parent\n"
                "MacroCategories:\n"
                "  ExpressionContinuationMacros:\n"
                "    - CHILD_CONTINUATION\n"
                "  DeclarationModifierMacros:\n"
                "    - CHILD_PREFIX\n"
                "  StatementPrefixMacros:\n"
                "    - CHILD_STATEMENT_PREFIX\n"
                "  MethodDeclarationMacros:\n"
                "    - CHILD_METHOD\n"
                "    - SHARED_METHOD\n"
                "  ItemMacros:\n"
                "    - CHILD_SEMILESS\n"
                "  ItemSuffixMacros:\n"
                "    - CHILD_SUFFIX\n"
                "  StatementArgumentMacros:\n"
                "    - CHILD_STATEMENT\n"
                "  TypeSpecifierMacros:\n"
                "    - CHILD_TYPE\n"
                "  PreprocessorArgumentMacros:\n"
                "    - CHILD_PP\n"
                "  ClassBeginMacros:\n"
                "    - CHILD_CLASS_BEGIN\n"
                "  ClassEndMacros:\n"
                "    - CHILD_CLASS_END\n",
                encoding="utf-8",
            )
            source = nested / "sample.cpp"
            source.write_text(
                "void Guarded() { Run(); } PARENT_SUFFIX CHILD_SUFFIX;\n"
                "int value = 1 PARENT_CONTINUATION CHILD_CONTINUATION(2);\n"
                "PARENT_PREFIX int ParentDeclaration();\n"
                "CHILD_PREFIX int ChildDeclaration();\n"
                "PARENT_CLASS_BEGIN(Parent) public: int Read(){return 1;} PARENT_CLASS_END\n"
                "CHILD_CLASS_BEGIN(Child) private: int value_; CHILD_CLASS_END(Child)\n"
                "struct Signatures {\n"
                "PARENT_METHOD(Result, Parent, (Value* parent));\n"
                "CHILD_METHOD(Result, Child, (Value&& child));\n"
                "SHARED_METHOD(Result, Shared, (Value& shared), (ref(&)));\n"
                "};\n"
                "typedef PARENT_TYPE(Value) ParentType;\n"
                "typedef CHILD_TYPE(Value) ChildType;\n"
                "PARENT_SEMILESS()\n"
                "CHILD_SEMILESS()\n"
                "void Exercise(){\n"
                "if(enabled) PARENT_STATEMENT_PREFIX Run();\n"
                "CHILD_STATEMENT_PREFIX(values) { Run(); }\n"
                "PARENT_STATEMENT(auto parent=Make(),Error);\n"
                "CHILD_STATEMENT(auto child=Make(),Error);\n"
                'PARENT_PP("parent",PP_CAT(+, =));\n'
                'CHILD_PP("child",PP_CAT(+, =));\n'
                "}\n",
                encoding="utf-8",
            )

            result = native_format(str(source), cwd=nested)

            self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
            self.assertIn("void Guarded() { Run(); } PARENT_SUFFIX CHILD_SUFFIX;", result.stdout)
            self.assertIn("PARENT_METHOD(Result, Parent, (Value* parent));", result.stdout)
            self.assertIn("CHILD_METHOD(Result, Child, (Value&& child));", result.stdout)
            self.assertIn("SHARED_METHOD(Result, Shared, (Value& shared), (ref(&)));", result.stdout)

    def test_ignore_file_skips_simple_directory_entries(self) -> None:
        build_dir = TEST_TEMP_ROOT
        build_dir.mkdir(exist_ok=True)

        with tempfile.TemporaryDirectory(prefix="format_ignore_", dir=build_dir) as temp_dir:
            root = Path(temp_dir)
            vendor = root / "src" / "vendor"
            vendor.mkdir(parents=True)
            shutil.copyfile(STRICTFMT_ROOT / ".cpp-format", root / ".cpp-format")
            (root / ".cpp-format-ignore").write_text("src/vendor\n", encoding="utf-8")
            source = vendor / "ignored.cpp"
            source.write_text("int main(){return 1;}\n", encoding="utf-8")

            result = native_format("--dry-run", str(source), cwd=root)

            self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
            self.assertIn("Checked 0 files. 0/0 LOC will change.", result.stdout)
            self.assertIn("Skipped 1 ignored file", result.stdout)

    def test_no_input_prints_help_instead_of_reading_stdin(self) -> None:
        result = native_format()

        self.assertEqual(0, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
        self.assertEqual("", result.stderr)
        self.assertIn("Usage:", result.stdout)
        self.assertIn("strictfmt [options] [ <file>... | -r <path> | --stdin | --files <path> ]", result.stdout)
        self.assertIn("--dump-syntax-tree", result.stdout)
        self.assertIn("--dump-break-tree", result.stdout)
        self.assertIn("--style <config-file>", result.stdout)

    def test_invalid_native_usage_is_rejected(self) -> None:
        invalid_cases = [
            ("-i",),
            ("-i", "--dry-run", str(TEST_ROOT / OUTPUT_FIXTURE)),
            ("-i", "--diff", str(TEST_ROOT / OUTPUT_FIXTURE)),
            ("--dry-run", "--diff", str(TEST_ROOT / OUTPUT_FIXTURE)),
            ("--style",),
            ("--dump",),
            ("--dump-syntax-tree",),
            ("--dump-syntax-tree", str(TEST_ROOT / OUTPUT_FIXTURE), "--stdin"),
            ("--dump-syntax-tree", str(TEST_ROOT / OUTPUT_FIXTURE), "--dry-run"),
            ("--dump-syntax-tree", str(TEST_ROOT / OUTPUT_FIXTURE), "--diff"),
            ("--dump-break-tree", str(TEST_ROOT / OUTPUT_FIXTURE), "--concurrency", "1"),
            ("--stdin", "--dump-syntax-tree", "--validate"),
            ("--stdin", "--dump-break-tree", "--validate"),
            ("--stdin", "--dump-syntax-tree", "--dump-break-tree"),
            ("--files",),
            ("-r",),
            ("--concurrency",),
            ("--concurrency", "0"),
            ("--concurrency", "nope"),
            ("--stdin", "-i"),
            ("--stdin-filename",),
            ("--stdin", "--stdin-filename", ""),
            ("--stdin-filename", "widget.cpp"),
            ("--stdin", str(TEST_ROOT / OUTPUT_FIXTURE)),
            ("--unknown",),
        ]

        for args in invalid_cases:
            with self.subTest(args=args):
                result = native_format(*args)

                self.assertEqual(2, result.returncode, msg=f"stdout:\n{result.stdout}\n\nstderr:\n{result.stderr}")
                self.assertIn("Usage:", result.stderr)
