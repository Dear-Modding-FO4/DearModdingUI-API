import argparse
import json
import os
import re
import tempfile
from pathlib import Path


class GenerationError(RuntimeError):
    pass


def load_schema(path: Path) -> dict:
    try:
        schema = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise GenerationError(f"cannot read {path}: {error}") from error
    required = {"contract", "docs", "enums", "signatures", "operations", "operationMinors"}
    if not isinstance(schema, dict) or set(schema) != required:
        raise GenerationError(f"schema must contain exactly {sorted(required)}")
    operations = schema["operations"]
    if [operation[0] for operation in operations] != list(
        range(1, len(operations) + 1)
    ):
        raise GenerationError("operation IDs must be contiguous")
    names = [operation[1] for operation in operations]
    if len(names) != len(set(names)) or set(names) != set(schema["signatures"]):
        raise GenerationError("operation names and signatures must match exactly")
    docs = schema["docs"]
    if set(docs) != {"header", "operations"} or not set(docs["operations"]) <= set(names):
        raise GenerationError("docs must hold a header and comments for known operations")
    boundaries = schema["operationMinors"]
    if (
        not isinstance(boundaries, dict)
        or any(minor not in {str(value) for value in range(1, schema["contract"]["abiMinor"] + 1)}
               for minor in boundaries)
        or any(not isinstance(first, int) or not 1 <= first <= len(operations)
               for first in boundaries.values())
        or [boundaries[minor] for minor in sorted(boundaries, key=int)] !=
        sorted(set(boundaries.values()))
    ):
        raise GenerationError("operation minors must name ordered first slots within the ABI minor")
    return schema


def operation_minor(schema: dict, operation_id: int) -> int:
    return max(
        (int(minor) for minor, first in schema["operationMinors"].items()
         if operation_id >= first),
        default=0,
    )


def atomic_write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    descriptor, temporary_name = tempfile.mkstemp(
        prefix=f".{path.name}.", suffix=".tmp", dir=path.parent, text=True
    )
    temporary = Path(temporary_name)
    try:
        with os.fdopen(descriptor, "w", encoding="utf-8", newline="\n") as output:
            output.write(text)
            output.flush()
            os.fsync(output.fileno())
        os.replace(temporary, path)
    finally:
        if temporary.exists():
            temporary.unlink()


def upper_snake(name: str) -> str:
    result = []
    for index, character in enumerate(name):
        if character.isupper() and index and (
            not name[index - 1].isupper()
            or (index + 1 < len(name) and name[index + 1].islower())
        ):
            result.append("_")
        result.append(character.upper())
    return "".join(result)


def c_macro(c_name: str) -> str:
    if c_name.startswith("DMUI_UI"):
        return "DMUI_UI_" + upper_snake(c_name[len("DMUI_UI") :])
    if c_name.startswith("DMUI_"):
        return "DMUI_" + upper_snake(c_name[len("DMUI_") :])
    raise GenerationError(f"UI C type does not use the DMUI prefix: {c_name}")


def declaration(type_name: str, name: str) -> str:
    return f"{type_name} {name}"


def comment_lines(text: list) -> list:
    return [f"// {line}".rstrip() for line in text]


def render_c_header(schema: dict) -> str:
    operations = schema["operations"]
    signatures = schema["signatures"]
    docs = schema["docs"]
    lines = [
        "#pragma once",
        "",
        "// Generated from schema/ui-contract.json; do not edit.",
        "",
        "#include <DearModdingUI/API.h>",
        "",
        *comment_lines(docs["header"]),
        "",
    ]
    for enum in schema["enums"]:
        c_name = enum["cName"]
        lines.append(f"typedef uint32_t {c_name};")
        lines.append(f"#define {c_macro(c_name)}_NONE 0u")
        for name, value in enum["values"]:
            lines.append(
                f"#define {c_macro(c_name)}_{upper_snake(name)} {value}u"
            )
        lines.append("")

    for _, name, _, _ in operations:
        parameters = ",\n\t".join(
            declaration(type_name, argument_name)
            for type_name, argument_name in signatures[name]
        )
        lines.extend(
            [
                *comment_lines(docs["operations"].get(name, [])),
                f"typedef DMUI_Result (DMUI_CALL *DMUI_UI{name}Fn)(",
                f"\t{parameters}) DMUI_NOEXCEPT;",
            ]
        )
    lines.extend(
        [
            "",
            "typedef struct DMUI_UIAPI",
            "{",
        ]
    )
    for _, name, field, _ in operations:
        lines.append(f"\tDMUI_UI{name}Fn {field};")
    lines.extend(["} DMUI_UIAPI;", ""])
    return "\n".join(lines)


def render_checked_header(schema: dict) -> str:
    lines = [
        "#pragma once",
        "",
        "// Generated from schema/ui-contract.json; do not edit.",
        "// Included by DearModdingUI/UI.h after its context implementation.",
        "",
        "namespace dmui::detail",
        "{",
    ]
    for operation_id, _, field, _ in schema["operations"]:
        minor = operation_minor(schema, operation_id)
        if minor:
            lines.extend([
                "\ttemplate <>",
                f"\tinline constexpr uint32_t SlotAbiMinor<&DMUI_UIAPI::{field}>{{ {minor}u }};",
            ])
    lines.extend([
        "}",
        "",
        "namespace dmui::ui",
        "{",
        "\tusing Vec2 = DMUI_Vec2;",
        "\tusing Color32 = uint32_t;",
        "\tusing ID = uint32_t;",
        "",
    ])
    for enum in schema["enums"]:
        name = enum["name"]
        c_name = enum["cName"]
        lines.extend(
            [
                f"\tenum class {name} : uint32_t",
                "\t{",
                "\t\tkNone = 0u,",
            ]
        )
        values = [
            (value_name, f"{c_macro(c_name)}_{upper_snake(value_name)}")
            for value_name, _ in enum["values"]
        ]
        for index, (value_name, value) in enumerate(values):
            comma = "," if index + 1 < len(values) else ""
            lines.append(f"\t\tk{value_name} = {value}{comma}")
        lines.extend(["\t};", ""])
        if enum["kind"] == "flags":
            lines.extend(
                [
                    f"\t[[nodiscard]] constexpr {name} operator|(",
                    f"\t\t{name} a_left, {name} a_right) noexcept",
                    "\t{",
                    f"\t\treturn static_cast<{name}>(",
                    "\t\t\tstatic_cast<uint32_t>(a_left) |",
                    "\t\t\tstatic_cast<uint32_t>(a_right));",
                    "\t}",
                    "",
                    f"\t[[nodiscard]] constexpr {name} operator&(",
                    f"\t\t{name} a_left, {name} a_right) noexcept",
                    "\t{",
                    f"\t\treturn static_cast<{name}>(",
                    "\t\t\tstatic_cast<uint32_t>(a_left) &",
                    "\t\t\tstatic_cast<uint32_t>(a_right));",
                    "\t}",
                    "",
                    f"\tconstexpr {name}& operator|=(",
                    f"\t\t{name}& a_left, {name} a_right) noexcept",
                    "\t{",
                    "\t\ta_left = a_left | a_right;",
                    "\t\treturn a_left;",
                    "\t}",
                    "",
                ]
            )
    lines.extend(["\tnamespace checked", "\t{"])
    for _, name, field, _ in schema["operations"]:
        parameters = schema["signatures"][name][1:]
        rendered = ",\n\t\t".join(
            declaration(type_name, argument_name)
            for type_name, argument_name in parameters
        )
        arguments = ", ".join(argument_name for _, argument_name in parameters)
        lines.extend(
            [
                f"\t\t[[nodiscard]] inline DMUI_Result {name}(",
                f"\t\t\t{rendered}) noexcept" if rendered else "\t\t\tvoid) noexcept",
                "\t\t{",
                f"\t\t\treturn detail::Invoke<&DMUI_UIAPI::{field}>(",
                f"\t\t\t\t{arguments});",
                "\t\t}",
                "",
            ]
        )
    if lines[-1] == "":
        lines.pop()
    lines.extend(["\t}", "}", ""])
    return "\n".join(lines)


def render_host_bindings(schema: dict) -> str:
    lines = [
        "#pragma once",
        "",
        "// Generated from schema/ui-contract.json; do not edit.",
        "",
        "#include <DearModdingUI/CUIAPI.h>",
        "",
        "namespace DearModdingUI::UI::Bindings",
        "{",
    ]
    for _, name, _, _ in schema["operations"]:
        parameters = ",\n\t\t".join(
            declaration(type_name, f"a_{argument_name}")
            for type_name, argument_name in schema["signatures"][name]
        )
        lines.extend(
            [
                f"\t[[nodiscard]] DMUI_Result DMUI_CALL {name}(",
                f"\t\t{parameters}) noexcept;",
            ]
        )
    lines.extend(
        [
            "",
            "\t[[nodiscard]] inline DMUI_UIAPI MakeAPI() noexcept",
            "\t{",
            "\t\treturn {",
        ]
    )
    for index, (_, name, _, _) in enumerate(schema["operations"]):
        comma = "," if index + 1 < len(schema["operations"]) else ""
        lines.append(f"\t\t\t&{name}{comma}")
    lines.extend(["\t\t};", "\t}", "}", ""])
    return "\n".join(lines)


# Toolchain and version-word macros legitimately vary; everything else in API.h is ABI.
UNVERSIONED_DEFINES = {
    "DMUI_EXTERN_C",
    "DMUI_NOEXCEPT",
    "DMUI_CALL",
    "DMUI_EXPORT",
    "DMUI_ABI_MINOR",
    "DMUI_ABI_VERSION",
}


def normalize(text: str) -> str:
    return " ".join(text.split())


def build_host_manifest(api_text: str) -> dict:
    text = re.sub(r"//[^\n]*", "", api_text)
    return {
        "defines": {
            name: normalize(value)
            for name, value in re.findall(r"^#define (DMUI_\w+) (.+)$", text, re.M)
            if name not in UNVERSIONED_DEFINES
        },
        "types": {
            name: normalize(type_name)
            for type_name, name in re.findall(
                r"^typedef (?!struct )([^;()]+?) (DMUI_\w+);$", text, re.M
            )
        },
        "functions": {
            name: f"{normalize(result)} ({normalize(parameters)}){qualifier}"
            for result, name, parameters, qualifier in re.findall(
                r"typedef ([^;{}]+?) ?\(DMUI_CALL \*(DMUI_\w+)\)\(([^;]*?)\)( DMUI_NOEXCEPT)?;",
                text,
                re.S,
            )
        },
        "structs": {
            name: [normalize(field) for field in body.split(";") if field.strip()]
            for name, body in re.findall(
                r"typedef (?:struct|union) (DMUI_\w+)\s*\{(.*?)\}\s*\1;", text, re.S
            )
        },
    }


def read_api_header(schema_path: Path) -> str:
    return (schema_path.parents[1] / "include/DearModdingUI/API.h").read_text(
        encoding="utf-8"
    )


def build_manifest(schema: dict, api_text: str) -> dict:
    return {
        "contract": schema["contract"],
        "enums": [
            {
                "name": enum["name"],
                "cName": enum["cName"],
                "kind": enum["kind"],
                "values": [
                    {"name": name, "value": value}
                    for name, value in enum["values"]
                ],
            }
            for enum in schema["enums"]
        ],
        "operations": [
            {
                "id": operation_id,
                "name": name,
                "field": field,
                "kind": kind,
                "sinceMinor": operation_minor(schema, operation_id),
                "signature": schema["signatures"][name],
            }
            for operation_id, name, field, kind in schema["operations"]
        ],
        "host": build_host_manifest(api_text),
    }


def load_baseline_manifest(path: Path) -> dict:
    try:
        manifest = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise GenerationError(f"cannot read compatibility baseline {path}: {error}") from error
    required = {"contract", "enums", "operations", "host"}
    if not isinstance(manifest, dict) or set(manifest) != required:
        raise GenerationError(
            f"compatibility baseline must contain exactly {sorted(required)}"
        )
    return manifest


def abi_version(manifest: dict) -> tuple[int, int]:
    contract = manifest["contract"]
    return contract["abiMajor"], contract["abiMinor"]


# Frozen layouts with no structSize. DMUI_HostAPI is absent: it grows by slot.
FROZEN_STRUCTS = {
    "DMUI_Vec2",
    "DMUI_LayoutCell",
    "DMUI_Placement",
    "DMUI_NumericValue",
    "DMUI_DrawCommand",
}


def is_sized(fields: list) -> bool:
    return bool(fields) and fields[0] == "uint32_t structSize"


def field_name(field: str) -> str:
    return re.sub(r"\[.*\]", "", field.split()[-1]).lstrip("*")


def validate_sized_structs(manifest: dict) -> None:
    structs = manifest["host"]["structs"]
    # A draw command is sized by the header it starts with.
    unsized = sorted(
        name
        for name, fields in structs.items()
        if name not in FROZEN_STRUCTS
        and name != "DMUI_HostAPI"
        and not is_sized(fields)
        and fields[:1] != ["DMUI_DrawCommand command"]
    )
    if unsized:
        raise GenerationError(
            f"structs must start with uint32_t structSize: {', '.join(unsized)}"
        )
    # A sized struct held by value would move its owner's fields when it grows.
    embedded = sorted(
        f"{name}.{field_name(field)}"
        for name, fields in structs.items()
        for field in fields
        if "*" not in field and is_sized(structs.get(field.split()[0], []))
    )
    if embedded:
        raise GenerationError(
            f"sized structs must be held by pointer: {', '.join(embedded)}"
        )


def render_layout_checks(manifest: dict) -> str:
    lines = [
        "// Generated from DearModdingUI/API.h; do not edit.",
        "",
        "#include <DearModdingUI/API.h>",
        "",
        "#include <cstddef>",
        "",
        "// A struct that ended in padding would let a later minor add a field",
        "// without changing its size, which structSize could not report.",
    ]
    for name, fields in manifest["host"]["structs"].items():
        if is_sized(fields):
            last = field_name(fields[-1])
            lines.append(
                f"static_assert(offsetof({name}, {last}) + sizeof({name}::{last}) == "
                f"sizeof({name}));"
            )
    return "\n".join(lines) + "\n"


def is_prefix(older: list, newer: list) -> bool:
    return newer[: len(older)] == older


def changed_entries(older: dict, newer: dict) -> list[str]:
    return [name for name, value in older.items() if newer.get(name) != value]


def validate_compatibility(current: dict, baseline: dict) -> None:
    current_version = abi_version(current)
    baseline_version = abi_version(baseline)
    if current_version < baseline_version:
        raise GenerationError("DMUI ABI version cannot decrease")
    if current_version[0] > baseline_version[0]:
        return
    if current_version == baseline_version:
        if current != baseline:
            raise GenerationError(
                "ABI contract changed without a DMUI_ABI_MINOR or DMUI_ABI_MAJOR change"
            )
        return

    # Minors only append, so published slots, fields, and values keep their meaning.
    breaking = "requires a DMUI_ABI_MAJOR change"
    if dict(current["contract"], abiMinor=0) != dict(
        baseline["contract"], abiMinor=0
    ):
        raise GenerationError(f"changing contract metadata {breaking}")
    if not is_prefix(baseline["operations"], current["operations"]):
        raise GenerationError(f"changing or removing UI operations {breaking}")
    if any(
        not baseline_version[1] < operation["sinceMinor"] <= current_version[1]
        for operation in current["operations"][len(baseline["operations"]):]
    ):
        raise GenerationError("new UI operations must name their introducing ABI minor")
    current_enums = {enum["name"]: enum for enum in current["enums"]}
    for enum in baseline["enums"]:
        candidate = current_enums.get(enum["name"])
        if (
            candidate is None
            or any(candidate[key] != enum[key] for key in ("cName", "kind"))
            or not is_prefix(enum["values"], candidate["values"])
        ):
            raise GenerationError(
                f"changing or removing enum {enum['name']} {breaking}"
            )

    host = current["host"]
    published = baseline["host"]
    changed = [
        name
        for section in ("defines", "types", "functions")
        for name in changed_entries(published[section], host[section])
    ]
    for name, fields in published["structs"].items():
        candidate = host["structs"].get(name, [])
        # The host table and sized structs append within a major; the rest are frozen.
        grows = name == "DMUI_HostAPI" or is_sized(fields)
        if not (is_prefix(fields, candidate) if grows else candidate == fields):
            changed.append(name)
    if changed:
        raise GenerationError(
            f"changing or removing {', '.join(sorted(changed))} {breaking}"
        )


def parse_arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Generate the stable DearModdingUI UI ABI."
    )
    parser.add_argument("--schema", required=True, type=Path)
    parser.add_argument("--c-header", required=True, type=Path)
    parser.add_argument("--checked-header", required=True, type=Path)
    parser.add_argument("--host-bindings", required=True, type=Path)
    parser.add_argument("--baseline-manifest", required=True, type=Path)
    parser.add_argument(
        "--layout-checks",
        type=Path,
        help="write the compile-time struct layout checks to this file",
    )
    parser.add_argument(
        "--update-baseline",
        action="store_true",
        help="record the validated schema as the published baseline",
    )
    return parser.parse_args()


def main() -> int:
    arguments = parse_arguments()
    schema = load_schema(arguments.schema.resolve())
    api_text = read_api_header(arguments.schema.resolve())
    major, minor = abi_version(schema)
    if (
        f"#define DMUI_ABI_MAJOR {major}u" not in api_text
        or f"#define DMUI_ABI_MINOR {minor}u" not in api_text
    ):
        raise GenerationError(
            "schema ABI must match DMUI_ABI_MAJOR and DMUI_ABI_MINOR in API.h"
        )
    current = build_manifest(schema, api_text)
    validate_sized_structs(current)
    baseline = load_baseline_manifest(arguments.baseline_manifest.resolve())
    # Refreshing an unchanged version is the deliberate development-slice escape hatch.
    if not arguments.update_baseline or abi_version(current) != abi_version(baseline):
        validate_compatibility(current, baseline)
    outputs = {
        arguments.c_header.resolve(): render_c_header(schema),
        arguments.checked_header.resolve(): render_checked_header(schema),
        arguments.host_bindings.resolve(): render_host_bindings(schema),
    }
    if arguments.layout_checks:
        outputs[arguments.layout_checks.resolve()] = render_layout_checks(current)
    if arguments.update_baseline:
        outputs[arguments.baseline_manifest.resolve()] = (
            json.dumps(current, indent=2) + "\n"
        )
    for path, text in outputs.items():
        atomic_write(path, text)
        print(f"Wrote {path} ({len(text.encode('utf-8'))} bytes).")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except GenerationError as error:
        print(f"error: {error}")
        raise SystemExit(1)
