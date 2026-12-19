#!/usr/bin/env python3
"""Report OCCT exported methods with no matching source definition.

Install: python -m pip install --only-binary=:all: "tree-sitter>=0.25,<0.27" "tree-sitter-cpp>=0.23,<0.24"
Print: python adm/scripts/find_missing_methods.py
Save: python adm/scripts/find_missing_methods.py --output missing-methods.txt

The scan resolves simple type aliases in the scanned sources without a compiler.
Include the files that declare the aliases and base classes in the source tree.
Review unmatched declarations before treating them as defects.

Some classes and their nested classes are excluded from the missing-method
check. To exclude another class, add its exact unqualified C++ name as a quoted
entry in EXCLUDED_CLASSES in this script. Do not include a namespace or file name.
The checker still scans those files for definitions and type aliases.
"""

import argparse
import re
import sys
from collections import namedtuple
from pathlib import Path

import tree_sitter_cpp
from tree_sitter import Language, Parser, Query, QueryCursor


CPP = Language(tree_sitter_cpp.language())
# A function declarator can also appear inside a variable or parameter declaration.
# scan_file checks its enclosing node before treating it as a method.
FUNCTIONS = Query(CPP, """
(function_declarator) @function
(function_definition (ERROR) body: (compound_statement)) @damaged_definition
""")
TYPES = Query(CPP, """
[(class_specifier) (struct_specifier) (union_specifier) (enum_specifier)
 (namespace_definition) (alias_declaration) (type_definition)] @type
""")
SUFFIXES = {".h", ".hh", ".hpp", ".hxx", ".cc", ".cpp", ".cxx", ".ipp", ".inl", ".lxx"}
OCCT_MACROS = re.compile(
    rb"\b(?:Standard_EXPORT|Standard_NODISCARD|DEFINE_STANDARD_ALLOC)\b"
    rb"|^[ \t]*DEFINE_STANDARD_RTTI_INLINE[ \t]*\([^()\r\n]*\)",
    re.MULTILINE,
)
CONDITIONAL_INITIALIZERS = re.compile(
    rb"^[ \t]*#[ \t]*if(?:def|ndef)?\b[^\n]*\n"
    rb"(?P<first>(?:(?![ \t]*#)[^\n]*\n)+)"
    rb"^[ \t]*#[ \t]*else\b[^\n]*\n"
    rb"(?P<second>(?:(?![ \t]*#)[^\n]*\n)+)"
    rb"^[ \t]*#[ \t]*endif\b[^\n]*",
    re.MULTILINE,
)
INITIALIZER_BRANCH = re.compile(rb"\s*[A-Za-z_]\w*\s*[(\{]")
DEBUG_ASSIGNMENT_PREFIX = re.compile(
    rb"^[ \t]*#[ \t]*ifdef[ \t]+OCCT_DEBUG[ \t]*\r?\n"
    rb"[ \t]*[A-Za-z_]\w*[ \t]+[A-Za-z_]\w*[ \t]*=[ \t]*\r?\n"
    rb"[ \t]*#[ \t]*endif[ \t]*(?=\r?$)",
    re.MULTILINE,
)
EXPORT = re.compile(rb"\bStandard_EXPORT\b")
CLASS_NODES = {"class_specifier", "struct_specifier", "union_specifier"}
DECLARATION_NODES = {"declaration", "field_declaration", "function_definition", "init_declarator"}
NAME_NODES = {"identifier", "field_identifier", "type_identifier"}
Method = namedtuple("Method", "path line signature")

TYPE_NAME = re.compile(r"(?:::)?[A-Za-z_]\w*(?:::[A-Za-z_]\w*)*", re.ASCII)
CV = {"const", "volatile"}
EXCLUDED_CLASSES = {
    "ShapePersistent_HSequence",
    "StdLPersistent_Collection",
    "StdLPersistent_HString",
    "StdLPersistent_Value",
    "IGESData_FileRecognizer",
    "IGESData_SpecificLib",
    "IGESData_WriterLib",
    "StepData_FileRecognizer",
    "StepData_WriterLib",
    "Interface_GeneralLib",
    "Interface_ReaderLib",
    "BRepFill_ComputeCLine",
    "BRepBlend_AppSurf",
    "Geom2dInt_ExactIntersectionPointOfTheIntPCurvePCurveOfGInter",
    "Geom2dInt_GInter",
    "Geom2dInt_IntConicCurveOfGInter",
    "Geom2dInt_TheDistBetweenPCurvesOfTheIntPCurvePCurveOfGInter",
    "Geom2dInt_TheIntConicCurveOfGInter",
    "Geom2dInt_TheIntersectorOfTheIntConicCurveOfGInter",
    "Geom2dInt_TheIntPCurvePCurveOfGInter",
    "Geom2dInt_ThePolygon2dOfTheIntPCurvePCurveOfGInter",
    "GeomFill_AppSurf",
    "GeomFill_AppSweep",
    "GeomInt_BSpParFunctionOfMyBSplGradientOfTheComputeLineOfWLApprox",
    "GeomInt_BSpParLeastSquareOfMyBSplGradientOfTheComputeLineOfWLApprox",
    "GeomInt_MyBSplGradientOfTheComputeLineOfWLApprox",
    "GeomInt_MyGradientbisOfTheComputeLineOfWLApprox",
    "GeomInt_MyGradientOfTheComputeLineBezierOfWLApprox",
    "GeomInt_ParFunctionOfMyGradientbisOfTheComputeLineOfWLApprox",
    "GeomInt_ParFunctionOfMyGradientOfTheComputeLineBezierOfWLApprox",
    "GeomInt_ParLeastSquareOfMyGradientbisOfTheComputeLineOfWLApprox",
    "GeomInt_ParLeastSquareOfMyGradientOfTheComputeLineBezierOfWLApprox",
    "GeomInt_ResConstraintOfMyGradientbisOfTheComputeLineOfWLApprox",
    "GeomInt_ResConstraintOfMyGradientOfTheComputeLineBezierOfWLApprox",
    "GeomInt_TheComputeLineBezierOfWLApprox",
    "GeomInt_TheComputeLineOfWLApprox",
    "GeomInt_TheFunctionOfTheInt2SOfThePrmPrmSvSurfacesOfWLApprox",
    "GeomInt_TheImpPrmSvSurfacesOfWLApprox",
    "GeomInt_TheInt2SOfThePrmPrmSvSurfacesOfWLApprox",
    "GeomInt_TheMultiLineOfWLApprox",
    "GeomInt_ThePrmPrmSvSurfacesOfWLApprox",
    "GeomInt_TheZerImpFuncOfTheImpPrmSvSurfacesOfWLApprox",
    "GeomInt_WLApprox",
    "IntCurve_IntImpConicParConic",
    "IntCurveSurface_HInter",
    "IntCurveSurface_TheCSFunctionOfHInter",
    "IntCurveSurface_TheExactHInter",
    "IntCurveSurface_TheInterferenceOfHInter",
    "IntPatch_CurvIntSurf",
    "IntPatch_Polyhedron",
    "IntPatch_TheIWalking",
    "IntPatch_TheSearchInside",
    "IntPatch_TheSOnBounds",
    "IntPatch_TheSurfFunction",
    "IntWalk_TheFunctionOfTheInt2S",
    "IntWalk_TheInt2S",
    "Contap_TheIWalking",
    "Contap_TheSearch",
    "Contap_TheSearchInside",
    "HLRBRep_CInter",
    "HLRBRep_ExactIntersectionPointOfTheIntPCurvePCurveOfCInter",
    "HLRBRep_IntConicCurveOfCInter",
    "HLRBRep_InterCSurf",
    "HLRBRep_TheCSFunctionOfInterCSurf",
    "HLRBRep_TheDistBetweenPCurvesOfTheIntPCurvePCurveOfCInter",
    "HLRBRep_TheExactInterCSurf",
    "HLRBRep_TheIntConicCurveOfCInter",
    "HLRBRep_TheInterferenceOfInterCSurf",
    "HLRBRep_TheIntersectorOfTheIntConicCurveOfCInter",
    "HLRBRep_TheIntPCurvePCurveOfCInter",
    "HLRBRep_ThePolygon2dOfTheIntPCurvePCurveOfCInter",
    "BRepApprox_Approx",
    "BRepApprox_BSpParFunctionOfMyBSplGradientOfTheComputeLineOfApprox",
    "BRepApprox_BSpParLeastSquareOfMyBSplGradientOfTheComputeLineOfApprox",
    "BRepApprox_MyBSplGradientOfTheComputeLineOfApprox",
    "BRepApprox_MyGradientbisOfTheComputeLineOfApprox",
    "BRepApprox_MyGradientOfTheComputeLineBezierOfApprox",
    "BRepApprox_ParFunctionOfMyGradientbisOfTheComputeLineOfApprox",
    "BRepApprox_ParFunctionOfMyGradientOfTheComputeLineBezierOfApprox",
    "BRepApprox_ParLeastSquareOfMyGradientbisOfTheComputeLineOfApprox",
    "BRepApprox_ParLeastSquareOfMyGradientOfTheComputeLineBezierOfApprox",
    "BRepApprox_ResConstraintOfMyGradientbisOfTheComputeLineOfApprox",
    "BRepApprox_ResConstraintOfMyGradientOfTheComputeLineBezierOfApprox",
    "BRepApprox_TheComputeLineBezierOfApprox",
    "BRepApprox_TheComputeLineOfApprox",
    "BRepApprox_TheFunctionOfTheInt2SOfThePrmPrmSvSurfacesOfApprox",
    "BRepApprox_TheImpPrmSvSurfacesOfApprox",
    "BRepApprox_TheInt2SOfThePrmPrmSvSurfacesOfApprox",
    "BRepApprox_TheMultiLineOfApprox",
    "BRepApprox_ThePrmPrmSvSurfacesOfApprox",
    "BRepApprox_TheZerImpFuncOfTheImpPrmSvSurfacesOfApprox",
    "MAT_ListOfBisector",
    "MAT_ListOfEdge",
    "AppDef_BSplineCompute",
    "AppDef_BSpParFunctionOfMyBSplGradientOfBSplineCompute",
    "AppDef_BSpParLeastSquareOfMyBSplGradientOfBSplineCompute",
    "AppDef_Compute",
    "AppDef_MyBSplGradientOfBSplineCompute",
    "AppDef_MyGradientbisOfBSplineCompute",
    "AppDef_MyGradientOfCompute",
    "AppDef_ParFunctionOfMyGradientbisOfBSplineCompute",
    "AppDef_ParFunctionOfMyGradientOfCompute",
    "AppDef_ParFunctionOfTheGradient",
    "AppDef_ParLeastSquareOfMyGradientbisOfBSplineCompute",
    "AppDef_ParLeastSquareOfMyGradientOfCompute",
    "AppDef_ParLeastSquareOfTheGradient",
    "AppDef_ResConstraintOfMyGradientbisOfBSplineCompute",
    "AppDef_ResConstraintOfMyGradientOfCompute",
    "AppDef_ResConstraintOfTheGradient",
    "AppDef_TheFunction",
    "AppDef_TheGradient",
    "AppDef_TheLeastSquares",
    "AppDef_TheResolution",
    "Approx_FitAndDivide",
    "Approx_FitAndDivide2d",
    "AppDef_TheResol",
    "Cocoa_Window"
}


def tokens(node, omit=()):
    """Return the decoded leaf tokens of a Tree-sitter node in source order.

    Skip comments and all descendants of nodes in omit. Keep punctuation as
    separate tokens so callers can compare types without depending on whitespace.
    """
    if node in omit or node.type == "comment":
        return ()
    if not node.children:
        return (node.text.decode("utf-8", errors="replace"),)
    return tuple(token for child in node.children for token in tokens(child, omit))


def spelling(node):
    """Join a node's leaf tokens into a compact source spelling.

    Use this for names and qualifiers. The result is text, not a resolved C++ name.
    """
    return "".join(tokens(node))


def scopes(node):
    """Return named namespace and class scopes from outermost to innermost.

    Start with node itself, then follow its parents. Skip unnamed scopes and
    split a nested namespace declaration into individual scope components.
    """
    result = []
    while node is not None:
        if node.type in CLASS_NODES or node.type == "namespace_definition":
            name = node.child_by_field_name("name")
            if name is not None:
                result.append(spelling(name))
        node = node.parent
    return "::".join(reversed(result)).split("::") if result else []


class TypeAliases:
    """Resolve type names and aliases in named scopes and non-template base classes."""

    def __init__(self):
        """Create an empty index and a reusable query for type-related nodes.

        Call collect for each file, then finish once before resolving aliases.
        """
        self.names = set()
        self.aliases = {}
        self.base_names = {}
        self.bases = {}
        self.query = QueryCursor(TYPES)

    def collect(self, root):
        """Add names, alias targets, and base-class spellings from one syntax tree.

        Index named scopes across files and retain distinct spellings so lookup
        can detect conflicts. Skip function-local and anonymous-namespace names,
        and do not index alias template targets for substitution.
        """
        for node in self.query.captures(root).get("type", ()):
            if any(
                parent.type in {"function_definition", "lambda_expression"}
                or (parent.type == "namespace_definition" and parent.child_by_field_name("name") is None)
                for parent in ancestors(node)
            ):
                continue
            is_alias = node.type in {"type_definition", "alias_declaration"}
            name = node.child_by_field_name("declarator" if node.type == "type_definition" else "name")
            if name is None or (is_alias and name.type not in NAME_NODES):
                continue
            key = (*scopes(node.parent), *spelling(name).split("::"))
            self.names.update(key[:length] for length in range(1, len(key) + 1))
            if is_alias:
                if node.parent.type == "template_declaration":
                    continue
                target = node.child_by_field_name("type")
                if target is not None and not target.has_error:
                    self.aliases.setdefault(key, set()).add(tokens(target))
            elif node.type in CLASS_NODES:
                for child in node.named_children:
                    if child.type == "base_class_clause":
                        self.base_names.setdefault(key, set()).add(tuple(
                            spelling(base) for base in child.named_children
                            if base.type != "access_specifier" and base.type != "comment"
                        ))

    def finish(self):
        """Resolve collected base-class spellings against the completed name index.

        Look up simple base names relative to the class's enclosing scope.
        Skip unresolved or template base names and conflicting base lists.
        """
        for owner, alternatives in self.base_names.items():
            if len(alternatives) != 1:
                continue
            parents = []
            for name in next(iter(alternatives)):
                if TYPE_NAME.fullmatch(name):
                    parent = self.lookup(name, owner[:-1], inherit=False)
                    if parent is not None:
                        parents.append(parent)
            self.bases[owner] = tuple(parents)

    def members(self, owner, name, seen):
        """Return the set of indexed matches for one name in a class or namespace.

        A direct member hides inherited matches. Otherwise search all known bases
        and use seen to avoid revisiting a class on the current inheritance path.
        """
        key = (*owner, name)
        if key in self.names:
            return {key}
        if owner in seen:
            return set()
        return {
            match for base in self.bases.get(owner, ())
            for match in self.members(base, name, seen | {owner})
        }

    def lookup(self, name, owner, inherit=True):
        """Return the indexed scope tuple for a uniquely visible name, or None.

        Try enclosing scopes from nearest to farthest, or start at global scope
        for names beginning with '::'. Resolve qualified components in order.
        Set inherit to False to consider only directly indexed names.
        """
        parts = name.removeprefix("::").split("::")
        lengths = (0,) if name.startswith("::") else range(len(owner), -1, -1)
        for length in lengths:
            scope = owner[:length]
            if inherit:
                matches = self.members(scope, parts[0], set())
            else:
                key = (*scope, parts[0])
                matches = {key} if key in self.names else set()
            if not matches:
                continue
            for part in parts[1:]:
                if len(matches) != 1:
                    return None
                scope = next(iter(matches))
                key = (*scope, part)
                matches = self.members(scope, part, set()) if inherit else (
                    {key} if key in self.names else set()
                )
            return next(iter(matches)) if len(matches) == 1 else None
        return None

    def canonical(self, alias, seen):
        """Return match tokens for an indexed alias, or None for conflicts or cycles.

        Expand built-in type spellings and follow simple alias chains in the
        alias's defining scope. For other targets, use the alias's fully qualified
        identity instead of guessing whether different target spellings are equal.
        """
        targets = self.aliases[alias]
        if len(targets) != 1 or alias in seen:
            return None
        target = next(iter(targets))
        if target and all(token in {
            "bool", "char", "char8_t", "char16_t", "char32_t", "double", "float", "int",
            "long", "short", "signed", "unsigned", "void", "wchar_t",
        } for token in target):
            return target
        name = "".join(target)
        name_tokens = tuple(part for part in re.split(r"(::)", name) if part)
        if TYPE_NAME.fullmatch(name) and target == name_tokens:
            nested = self.lookup(name, alias[:-1])
            if nested in self.aliases:
                return self.canonical(nested, seen | {alias})
        # Preserve alias identity for complex targets rather than guessing their type.
        return ("@alias:" + "::".join(alias),)

    def parameter(self, parameter, owner):
        """Normalize a parameter's leading type name using lookup in owner.

        Preserve qualifiers, pointers, references, and other surrounding tokens.
        Resolve aliases or qualify indexed names so explicit and implicit scopes
        match. Also normalize type names in template arguments. Leave unresolved
        names unchanged.
        """
        start = 0
        while start < len(parameter) and parameter[start] in CV:
            start += 1
        end = start + (parameter[start:start + 1] == ("::",))
        if end >= len(parameter) or not TYPE_NAME.fullmatch(parameter[end]):
            return parameter
        end += 1
        while parameter[end:end + 1] == ("::",) and end + 1 < len(parameter):
            end += 2
        if parameter[end:end + 1] == ("<",):
            return self.template_parameter(parameter, end, owner)
        name = self.lookup("".join(parameter[start:end]), owner)
        if name is None:
            return parameter
        if name in self.aliases:
            target = self.canonical(name, set())
        else:
            target = tuple(re.split(r"(::)", "::".join(name)))
        return (*parameter[:start], *target, *parameter[end:]) if target else parameter

    def template_parameter(self, parameter, opening, owner):
        """Resolve simple type arguments without rewriting expression arguments."""
        depth = 0
        start = opening + 1
        arguments = []
        for index in range(start, len(parameter)):
            token = parameter[index]
            if token == "<":
                depth += 1
            elif token == ">" and depth:
                depth -= 1
            elif depth == 0 and token in {",", ">"}:
                argument = parameter[start:index]
                if all(TYPE_NAME.fullmatch(part) or part in {"::", "<", ">", ",", "*", "&", "&&"}
                       for part in argument):
                    argument = self.parameter(argument, owner)
                arguments.extend(argument)
                arguments.append(token)
                if token == ">":
                    return (*parameter[:opening + 1], *arguments, *parameter[index + 1:])
                start = index + 1
            elif token in {"(", "[", "{"}:
                return parameter
        return parameter


def parameter_tokens(parameter):
    """Return type tokens for a parameter syntax node without its name or default.

    Walk through declarator wrappers to find the parameter name while retaining
    the type structure needed to distinguish overloads.
    """
    declarator = parameter.child_by_field_name("declarator")
    # Follow wrappers such as pointers and references to remove only the name,
    # not the symbols that distinguish overloads.
    while declarator is not None and declarator.type not in NAME_NODES:
        inner = declarator.child_by_field_name("declarator")
        if inner is None and declarator.type in {"reference_declarator", "parenthesized_declarator"}:
            inner = next(iter(declarator.named_children), None)
        declarator = inner
    default = parameter.child_by_field_name("default_value")
    return tuple(
        token
        for child in parameter.children
        if child != default and child.type != "="
        for token in tokens(child, (declarator,))
    )


def method_signature(function):
    """Extract the name, parameter token tuples, and member cv/ref qualifiers.

    Treat a sole void parameter as an empty list. Return None when the parsed
    declarator has errors or does not have a supported name or parameter list.
    """
    name = function.child_by_field_name("declarator")
    parameters = function.child_by_field_name("parameters")
    if name is None or parameters is None or function.has_error:
        return None
    if name.type not in NAME_NODES | {"qualified_identifier", "destructor_name", "operator_name"}:
        return None
    parameter_types = tuple(
        parameter_tokens(parameter)
        for parameter in parameters.children
        if (parameter.is_named and parameter.type != "comment") or parameter.type == "..."
    )
    # C++ uses both f(void) and f() to spell an empty parameter list.
    if parameter_types == (("void",),):
        parameter_types = ()
    qualifiers = tuple(
        spelling(child)
        for child in function.named_children
        if child.type in {"type_qualifier", "ref_qualifier"}
    )
    return spelling(name), parameter_types, qualifiers


def recover_definition(definition, parser):
    """Reparse a definition whose signature was damaged by full-file recovery.

    Require one clean, qualified function definition with a body. Return its
    match key in the original enclosing scope, or None if reparsing fails.
    """
    fragment = parser.parse(definition.text).root_node
    if fragment.has_error or len(fragment.named_children) != 1:
        return None
    recovered = fragment.named_children[0]
    if recovered.type != "function_definition" or recovered.child_by_field_name("body") is None:
        return None
    declarator = recovered.child_by_field_name("declarator")
    while declarator is not None and declarator.type in {"pointer_declarator", "reference_declarator"}:
        declarator = declarator.child_by_field_name("declarator") or next(
            iter(declarator.named_children), None
        )
    if declarator is None or declarator.type != "function_declarator":
        return None
    signature = method_signature(declarator)
    if signature is None or "::" not in signature[0]:
        return None
    name, parameters, qualifiers = signature
    qualified_name = "::".join((*scopes(definition.parent), name))
    return qualified_name, parameters, qualifiers


def conditional_source_view(source):
    """Project supported conditional fragments into one parseable source view.

    Both branches must start like a member initializer and end with a comma.
    Keep the first branch and mask the directives and alternate branch without
    shifting any offsets. Also omit debug-only variable declarations that end
    at '=' and leave their shared expression as a statement. This is a parser
    fallback, not platform preprocessing.
    """
    result = bytearray(source)
    for match in CONDITIONAL_INITIALIZERS.finditer(source):
        if not all(
            INITIALIZER_BRANCH.match(match[branch]) and match[branch].rstrip().endswith(b",")
            for branch in ("first", "second")
        ):
            continue
        for start, end in ((match.start(), match.start("first")), (match.end("first"), match.end())):
            result[start:end] = re.sub(rb"[^\r\n]", b" ", source[start:end])
    for match in DEBUG_ASSIGNMENT_PREFIX.finditer(source):
        result[match.start():match.end()] = re.sub(rb"[^\r\n]", b" ", match[0])
    return bytes(result)


PLATFORM_DIRECTIVE = re.compile(
    rb"^[ \t]*#[ \t]*(if|ifdef|ifndef|elif|else|endif)\b"
    rb"((?:\\\r?\n|[^\r\n])*?)(?=\r?$)",
    re.MULTILINE,
)
PLATFORM_EXPRESSION = re.compile(rb"(!?)[ \t]*defined[ \t]*\([ \t]*(_WIN32|OCCT_UWP)[ \t]*\)")
WINDOWS_MACROS = {b"_WIN32": True, b"OCCT_UWP": False}


def windows_source_view(source):
    """Select desktop Windows branches in groups with known platform guards.

    Leave unsupported groups intact. Mask directives and inactive branches
    without changing source offsets. This does not expand macros.
    """
    result = bytearray(source)
    groups = []
    for directive in PLATFORM_DIRECTIVE.finditer(source):
        kind, expression = directive.groups()
        condition = None
        if kind == b"endif":
            if not groups:
                continue
            branches = groups.pop()
            if any(active is None for _, active in branches):
                continue
            selected = next((index for index, (_, active) in enumerate(branches) if active), None)
            if selected is None:
                ranges = ((branches[0][0].start(), directive.end()),)
            else:
                following = branches[selected + 1][0] if selected + 1 < len(branches) else directive
                ranges = ((branches[0][0].start(), branches[selected][0].end()),
                          (following.start(), directive.end()))
            for start, end in ranges:
                result[start:end] = re.sub(rb"[^\r\n]", b" ", source[start:end])
            continue

        expression = expression.split(b"//", 1)[0].strip()
        if kind == b"else":
            condition = True
        elif kind in {b"ifdef", b"ifndef"} and expression in WINDOWS_MACROS:
            condition = WINDOWS_MACROS[expression] != (kind == b"ifndef")
        elif kind in {b"if", b"elif"} and (match := PLATFORM_EXPRESSION.fullmatch(expression)):
            condition = WINDOWS_MACROS[match[2]] != bool(match[1])

        if kind in {b"if", b"ifdef", b"ifndef"}:
            groups.append([])
        if groups:
            groups[-1].append((directive, condition))
    return bytes(result)


def scan_file(path, parser, query, aliases):
    """Parse one source file and add its type information to the alias index.

    Yield (signature key, location) for eligible exported declarations and
    (signature key, None) for recognized definitions. Skip declarations in
    excluded classes and their nested classes, and keep the original source
    locations for the report. Alias matching happens after all files are scanned.
    """
    source = path.read_bytes()
    # Mask known OCCT annotations without moving byte offsets. This lets the
    # parser read the declaration and lets us check its export in the original text.
    masked = OCCT_MACROS.sub(lambda match: b" " * len(match[0]), source)
    tree = parser.parse(masked)
    aliases.collect(tree.root_node)
    captures = query.captures(tree.root_node)
    for definition in captures.get("damaged_definition", ()):
        key = recover_definition(definition, parser)
        if key is not None:
            yield key, None
    if tree.root_node.has_error:
        for project in (conditional_source_view, windows_source_view):
            projected = project(masked)
            if projected == masked:
                continue
            alternate = parser.parse(projected)
            for function in query.captures(alternate.root_node).get("function", ()):
                owner = function.parent
                while owner is not None and owner.type in {"pointer_declarator", "reference_declarator"}:
                    owner = owner.parent
                if owner is None or owner.type != "function_definition" or owner.has_error:
                    continue
                if owner.child_by_field_name("body") is None:
                    continue
                signature = method_signature(function)
                if signature is not None:
                    name, parameter_types, qualifiers = signature
                    yield ("::".join((*scopes(owner.parent), name)), parameter_types, qualifiers), None
    for function in captures.get("function", ()):
        owner = function.parent
        # Pointer and reference return types can wrap the function declarator.
        while owner is not None and owner.type in {"pointer_declarator", "reference_declarator"}:
            owner = owner.parent
        if owner is None or owner.type not in DECLARATION_NODES:
            continue
        signature = method_signature(function)
        if signature is None:
            continue
        name, parameter_types, qualifiers = signature
        scope = scopes(owner.parent)
        qualified_name = "::".join((*scope, name))
        key = qualified_name, parameter_types, qualifiers
        special = {child.type for child in owner.named_children}
        # Tree-sitter can parse out-of-line '= default' and '= delete' as
        # initializers. It can also recover a macro-heavy body as a braced initializer.
        if owner.type == "init_declarator":
            value = owner.child_by_field_name("value")
            braced_body = (
                value is not None and "::" in name and value.type == "initializer_list"
                and not any(child.type == "=" for child in owner.children)
            )
            if owner.parent.type == "declaration" and (
                braced_body or (value is not None and value.text in {b"default", b"delete"})
            ):
                yield key, None
            elif owner.parent.type == "ERROR" and braced_body:
                # The recovery node lacks the return type. Supply a placeholder
                # so we can verify the declarator and body without the surrounding error.
                fragment = parser.parse(b"void " + masked[owner.start_byte:owner.end_byte]).root_node
                if not fragment.has_error and len(fragment.named_children) == 1:
                    recovered = fragment.named_children[0]
                    if recovered.type == "function_definition" and recovered.child_by_field_name("body"):
                        yield key, None
            continue
        if owner.type == "function_definition" and "pure_virtual_clause" not in special:
            yield key, None
            continue
        value = owner.child_by_field_name("default_value")
        if (
            owner.type == "field_declaration"
            and value is not None
            and value.type == "initializer_list"
            and not any(child.type == "=" for child in owner.children)
        ):
            yield key, None
            continue
        enclosing = {ancestor.type for ancestor in ancestors(owner)}
        if not enclosing & CLASS_NODES or "friend_declaration" in enclosing:
            continue
        if any(
            ancestor.type in CLASS_NODES
            and (class_name := ancestor.child_by_field_name("name")) is not None
            and spelling(class_name) in EXCLUDED_CLASSES
            for ancestor in ancestors(owner)
        ):
            continue
        # An export annotation can precede the parsed declaration, including on
        # the previous line. Look back over the whitespace left by masking it.
        start = owner.start_byte
        while start > 0 and masked[start - 1] in b" \t\r\n":
            start -= 1
        if not EXPORT.search(source, start, function.start_byte):
            continue
        # An ordinary pure virtual method can omit its body; a destructor cannot.
        if value is not None and value.text == b"0" and not name.startswith("~"):
            continue
        display = ", ".join(" ".join(parameter) for parameter in parameter_types)
        suffix = " " + " ".join(qualifiers) if qualifiers else ""
        location = Method(path, function.start_point.row + 1, f"{qualified_name}({display}){suffix}")
        yield key, location


def ancestors(node):
    """Yield a Tree-sitter node's parents from nearest to farthest.

    Exclude the input node itself and stop once the root has been yielded.
    """
    while node.parent is not None:
        node = node.parent
        yield node


def write_report(report, missing, count, source):
    """Write scan totals and candidate entries to the supplied text stream.

    Format each entry with a path relative to source, a one-based line number,
    and a signature. Do not close the stream; the caller owns it.
    """
    report.write(f"{len(missing)} candidates in {count} C++ files\n")
    report.write(f"Paths relative to: {source.resolve().as_posix()}\n")
    report.write(
        "Source-only results: review each candidate. Macros, parse errors, conditional code,\n"
        "and equivalent type spellings can affect matches.\n\n"
    )
    for path, line, signature in missing:
        report.write(f"{path.relative_to(source).as_posix()}:{line}: {signature}\n")


def main():
    """Parse CLI options, scan the selected source tree, and write the report.

    Collect declarations, definitions, and alias information before comparing
    signatures. Report sorted, unique unmatched declarations to standard output
    by default or to the requested file.
    """
    cli = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    cli.add_argument("--source", type=Path, default=Path(__file__).resolve().parents[2] / "src",
                     help="source directory to scan (default: OCCT src directory)")
    destination = cli.add_mutually_exclusive_group()
    destination.add_argument("--output", type=Path, help="write the report to this text file")
    destination.add_argument("--stdout", dest="output", action="store_const", const=None,
                             help="print the report to the terminal (default)")
    args = cli.parse_args()
    if not args.source.is_dir():
        cli.error(f"not a source directory: {args.source}")

    parser = Parser(CPP)
    query = QueryCursor(FUNCTIONS)
    aliases = TypeAliases()
    declarations = []
    definitions = set()
    count = 0
    for path in args.source.rglob("*"):
        if path.suffix.lower() not in SUFFIXES or not path.is_file():
            continue
        count += 1
        for key, location in scan_file(path, parser, query, aliases):
            if location is None:
                definitions.add(key)
            else:
                declarations.append((key, location))
    if not count:
        cli.error(f"no C++ source files under {args.source}")

    # Match after scanning all files so definitions can appear anywhere in the
    # selected tree. Deduplicate and sort entries for a stable report.
    aliases.finish()

    def canonical_key(key):
        """Normalize parameter aliases relative to the scope of the qualified method.

        Keep the qualified method name and member qualifiers unchanged so they
        still distinguish overloads.
        """
        name, parameters, qualifiers = key
        owner = tuple(name.rsplit("::", 1)[0].split("::")) if "::" in name else ()
        return name, tuple(aliases.parameter(parameter, owner) for parameter in parameters), qualifiers

    definitions = {canonical_key(key) for key in definitions}
    missing = sorted({location for key, location in declarations if canonical_key(key) not in definitions})
    if args.output is None:
        write_report(sys.stdout, missing, count, args.source)
    else:
        with args.output.open("w", encoding="utf-8", newline="\n") as report:
            write_report(report, missing, count, args.source)
        print(f"Wrote {len(missing)} candidates to {args.output}")


if __name__ == "__main__":
    main()