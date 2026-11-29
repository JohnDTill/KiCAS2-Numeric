"""Generate nodes statically to bypass dynamic memoisation of common values.
"""

from collections import namedtuple
import csv
import itertools
import logging
from math import gcd
from pathlib import Path

from codegen_task import CodegenTask

#PREMEMOISED_INT_MAX = 2**16-1  # The maximum integer which is prememoised
PREMEMOISED_INT_MAX = 150
PREMEMOISED_INT_MIN = -PREMEMOISED_INT_MAX  # The minimum integer which is prememoised

PREMEMOISED_INT_CPP_FN = "Integer::getStaticMemoised"
PREMEMOISED_RAT_CPP_ARRAY = "staticMemoisedRationals"
PREMEMOISED_RAT_CPP_FN = "Rational::getStaticMemoised"

# PREMEMOISED_RAT_MAP_MAX = 2**8-1  # The maximum rational which is prememoised
PREMEMOISED_RAT_MAP_MAX = 12

NUM_NODES = 0  # The number of nodes which have been pre-memoised
NODES = []


def claim_index(node) -> int:
    """Claim an index for a node."""
    global NUM_NODES, NODES
    index = NUM_NODES
    NUM_NODES += 1

    NODES.append(node)

    return index


def csv_to_list_of_tuples(csv_filepath, tuple_name="Entry", encoding="utf-8", delimiter=','):
    """
    Parse a CSV file to a list of named tuples.
    The first row of the CSV is assumed to contain headers,
    which are used to generate the named tuple properties.
    Tuple property names are converted to lowercase and spaces are replaced with underscores, '_'

    Every entry must be populated
    """
    with open(csv_filepath, encoding=encoding) as csv_file:
        reader = csv.reader(csv_file, delimiter=delimiter)
        headers = next(reader, None)
        headers = [header.replace(' ', '_') for header in headers]
        Entry = namedtuple(tuple_name, (' '.join(headers)).lower())
        return [Entry(*row) for row in reader]


NODE_TYPES = csv_to_list_of_tuples("node_types.csv")


def generate_constants() -> str:
    """Generate nodes for the constants listed in 'node_types.csv'."""
    constants = [node_type.name for node_type in NODE_TYPES if node_type.arity == "Constant"]
    constants_upper = [constant.upper() for constant in constants]
    constant_types = [f"TypeLiteral{constant}" for constant in constants]

    constant_types_str = ',\n'.join(constant_types) + ','
    constant_nodes = '\n'.join([
        f"inline constexpr Metadata {name}({claim_index(name)}, {_type});"
        for name, _type in zip(constants_upper, constant_types)
    ])

    return constant_types_str, constant_nodes


def generate_unary() -> str:
    """Generate nodes for the unary types listed in 'node_types.csv'."""
    filtered_nodes = [node_type.name for node_type in NODE_TYPES if node_type.arity == "Unary"]
    node_types = [f"Type{node}" for node in filtered_nodes]

    node_types_str = ',\n'.join(node_types) + ','
    node_cases_str = 'case ' + ':\ncase '.join(node_types) + ':'

    methods = [
        ("createUnary", "(const Metadata& child, NodePool& pool)"),
        ("memoiseUnary", "(const Metadata& child, NodePool& pool)"),
        ("memoiseUnaryNodeFromSamePoolNoCopy", "(const UnaryNode& node, NodePool& pool)"),
    ]

    instantiation_str = '\n'.join([
        f"template const UnaryNode& Unary::{method[0]}<{node}>{method[1]};"
        for node, method in itertools.product(node_types, methods)
    ])

    return node_types_str, node_cases_str, instantiation_str


def generate_binary() -> str:
    """Generate nodes for the binary types listed in 'node_types.csv'."""
    filtered_nodes = [node_type.name for node_type in NODE_TYPES if node_type.arity == "Binary"]
    node_types = [f"Type{node}" for node in filtered_nodes]
    commutative_types = [f"Type{node.name}" for node in NODE_TYPES if (
        node.arity == "Binary" and node.commutative == 'Y')]
    anticommutative_types = [f"Type{node.name}" for node in NODE_TYPES if (
        node.arity == "Binary" and node.commutative == 'N')]

    node_types_str = ',\n'.join(node_types) + ','
    node_cases_str = 'case ' + ':\ncase '.join(node_types) + ':'
    node_cases_commutative_str = 'case ' + ':\ncase '.join(commutative_types) + ':'
    node_cases_anticommutative_str = 'case ' + ':\ncase '.join(anticommutative_types) + ':'

    methods = [
        ("createBinary", "(const Metadata& lhs, const Metadata& rhs, NodePool& pool)"),
        ("memoiseBinary", "(const Metadata& lhs, const Metadata& rhs, NodePool& pool)"),
        ("memoiseBinaryNodeFromSamePoolNoCopy", "(const BinaryNode& node, NodePool& pool)"),
    ]

    instantiation_str = '\n'.join([
        f"template const BinaryNode& Binary::{method[0]}<{node}>{method[1]};"
        for node, method in itertools.product(node_types, methods)
    ])

    return (
        node_types_str,
        node_cases_str,
        node_cases_commutative_str,
        node_cases_anticommutative_str,
        instantiation_str
    )


def generate_nary() -> str:
    """Generate nodes for the n-ary types listed in 'node_types.csv'."""
    filtered_nodes = [node_type.name for node_type in NODE_TYPES if node_type.arity == "N-ary"]
    node_types = [f"Type{node}" for node in filtered_nodes]
    commutative_types = [f"Type{node.name}" for node in NODE_TYPES if (
        node.arity == "N-ary" and node.commutative == 'Y')]
    anticommutative_types = [f"Type{node.name}" for node in NODE_TYPES if (
        node.arity == "N-ary" and node.commutative == 'N')]

    node_types_str = ',\n'.join(node_types) + ','
    node_cases_str = 'case ' + ':\ncase '.join(node_types) + ':'
    node_cases_commutative_str = 'case ' + ':\ncase '.join(commutative_types) + ':'
    node_cases_anticommutative_str = 'case ' + ':\ncase '.join(anticommutative_types) + ':'

    methods = [
        ("memoiseNary", "(std::span<const Metadata* const> kids, NodePool& pool)"),
        ("memoiseNaryNodeFromSamePoolNoCopy", "(const NaryNode& node, NodePool& pool)"),
    ]

    instantiation_str = '\n'.join([
        f"template const NaryNode& Nary::createNary<{node}>(std::span<const Metadata* const> kids, NodePool& pool);"
        for node in node_types
    ])

    for method in methods:
        for node in node_types:
            order = "Ordered" if node in anticommutative_types else "Unordered"
            instantiation_str += (
                f"\ntemplate const NaryNode& Nary::{method[0]}{order}<{node}>{method[1]};"
            )

    instantiation_str += (
        '\n\n'
        '#ifdef SUPPORT_NONUNIQUE_UNSORTED'
    )

    order = "UnorderedNonunique"
    for method in methods:
        for node in commutative_types:
            instantiation_str += (
                f"\ntemplate const NaryNode& Nary::{method[0]}{order}<{node}>{method[1]};"
            )

    instantiation_str += (
        '\n#endif  // #ifdef SUPPORT_NONUNIQUE_UNSORTED\n'
    )

    return (
        node_types_str,
        node_cases_str,
        node_cases_commutative_str,
        node_cases_anticommutative_str,
        instantiation_str
    )


def generate_integer_data() -> str:
    """Generate a range of integers which is statically memoised."""
    gen = ""
    for i in range(PREMEMOISED_INT_MIN, 1+PREMEMOISED_INT_MAX):
        temp = "Positive" if i >= 0 else "Negative"
        index = claim_index(f'{PREMEMOISED_INT_CPP_FN}{temp}({abs(i)}).metadata')
        _type = (
            "TypeIntNativePos" if i > 0
            else "TypeIntNativeNeg" if i < 0
            else "TypeZero"
        )
        gen += f"    NativeIntegerNode({index}, {abs(i)}, {_type}),\n"
    gen += "\n"

    return gen


def generate_rationals():
    """Memoise all the rational numbers with terms under a certain value."""

    Rational = namedtuple('Rational', 'num den')

    def reduced_rational(num, den):
        """Return a rational number which is reduced to the lowest form."""
        if den < 0:
            num = -num
            den = -den
        greatest_common_divisor = gcd(num, den)
        return Rational(num // greatest_common_divisor, den // greatest_common_divisor)
    
    prememoised_rat_map_end = PREMEMOISED_RAT_MAP_MAX + 1
    reduced_rationals = {reduced_rational(num, den)
                         for num in range(1, prememoised_rat_map_end)
                         for den in range(1, prememoised_rat_map_end)}

    rationals_list = sorted(list(reduced_rationals))
    negative_rationals_list = [Rational(-r.num, r.den) for r in reversed(rationals_list)]
    rationals_list = [*negative_rationals_list, *rationals_list]
    reduced_rational_indices = {
        r: idx for idx, r in enumerate(rationals_list)
    }

    cnt_predef_rational = (
        "/// Total number of statically memoised rational numbers\n"
        f"    {len(rationals_list)}\n"
    )

    predef_rational = "/// A list of all unique statically memoised rational numbers\n"
    for r in rationals_list:
        _type = "TypeRatNativePos" if r.num > 0 else "TypeRatNativeNeg"
        si = "Positive" if r.num > 0 else "Negative"
        index = claim_index(f'{PREMEMOISED_RAT_CPP_FN}{si}({abs(r.num)}, {r.den})')
        predef_rational += f"    NativeRationalNode({index}, {abs(r.num)}, {r.den}, {_type}),\n"

    def get(num, den):
        if den == 0:
            index = "nullptr"
        else:
            r = reduced_rational(num, den)
            if r.num == 0 or r.den == 1:
                temp = "Positive" if r.num*r.den >= 0 else "Negative"
                index = f"&{PREMEMOISED_INT_CPP_FN}{temp}({abs(r.num)}).metadata"
            else:
                index = f"&{PREMEMOISED_RAT_CPP_ARRAY}[{reduced_rational_indices[r]}].metadata"
        return index

    rational_map = "/// A map from (num, den) => address of canonical statically memoised number.\n"
    for num in range(-PREMEMOISED_RAT_MAP_MAX, 1):
        for den in reversed(range(0, prememoised_rat_map_end)):
            if num == 0 and den == 0:
                break
            index = get(num, den)
            rational_map += f"    /* -{abs(num)}/{den} */ {index}, \\\n"
    for num in range(0, prememoised_rat_map_end):
            for den in range(0, prememoised_rat_map_end):
                index = get(num, den)
                rational_map += f"    /* {num}/{den} */ {index}, \\\n"
    rational_map += '\n'

    return cnt_predef_rational, predef_rational, rational_map


def main():
    """Generate code for the KiCAS constexpr memoised nodes."""
    if Path.cwd().name != "meta":
        logging.error("Must run codegen from meta directory")
        exit(1)
    
    logging.info("Iterating code generation tasks...")

    outputs = [
        Path("ki_cas_constexpr_memoised_node_codegen_constants_types.inc"),
        Path("ki_cas_constexpr_memoised_node_codegen_constants_decl.inc"),

        Path("ki_cas_constexpr_memoised_node_codegen_int_max.inc"),
        Path("ki_cas_constexpr_memoised_node_codegen_int_min.inc"),
        Path("ki_cas_constexpr_memoised_node_codegen_integer_data.inc"),

        Path("ki_cas_constexpr_memoised_node_codegen_rational_max_term.inc"),
        Path("ki_cas_constexpr_memoised_node_codegen_rational_count.inc"),
        Path("ki_cas_constexpr_memoised_node_codegen_rational_data.inc"),
        Path("ki_cas_constexpr_memoised_node_codegen_rational_map.inc"),

        Path("ki_cas_constexpr_memoised_node_codegen_cnt_static_memoised.inc"),
        Path("ki_cas_constexpr_memoised_node_codegen_static_memoised_nodes.inc"),

        Path("ki_cas_constexpr_memoised_node_codegen_unary_types.inc"),
        Path("ki_cas_constexpr_memoised_node_codegen_unary_cases.inc"),
        Path("ki_cas_constexpr_memoised_node_codegen_unary_instantiations.inc"),

        Path("ki_cas_constexpr_memoised_node_codegen_binary_types.inc"),
        Path("ki_cas_constexpr_memoised_node_codegen_binary_cases.inc"),
        Path("ki_cas_constexpr_memoised_node_codegen_binary_cases_commutative.inc"),
        Path("ki_cas_constexpr_memoised_node_codegen_binary_cases_anticommutative.inc"),
        Path("ki_cas_constexpr_memoised_node_codegen_binary_instantiations.inc"),

        Path("ki_cas_constexpr_memoised_node_codegen_nary_types.inc"),
        Path("ki_cas_constexpr_memoised_node_codegen_nary_cases.inc"),
        Path("ki_cas_constexpr_memoised_node_codegen_nary_cases_commutative.inc"),
        Path("ki_cas_constexpr_memoised_node_codegen_nary_cases_anticommutative.inc"),
        Path("ki_cas_constexpr_memoised_node_codegen_nary_instantiations.inc"),
    ]

    def do_gen():
        """Run all the scripts and return their outputs as a list."""

        constant_types, constant_nodes = generate_constants()
        integer_data = generate_integer_data()
        cnt_predef_rational, predef_rational, rational_map = generate_rationals()
        unary_types_str, unary_cases_str, unary_instantiation_str = generate_unary()
        binary_types, binary_cases, binary_cases_commutative, binary_cases_anticommutative, binary_instantiation = generate_binary()
        nary_types, nary_cases, nary_cases_commutative, nary_cases_anticommutative, nary_instantiation = generate_nary()
        
        nodes_str = '\n'.join([f'    &{node},' for node in NODES])

        contents = [
            "/// Enumeration of types for constant nodes\n"
            f"{constant_types}",

            "/// Declarations for constant nodes\n"
            f"{constant_nodes}",

            "/// The largest integer which is statically memoised, inclusive\n"
            f"    {PREMEMOISED_INT_MAX}",

            "/// The most negative integer magnitude which is statically memoised, inclusive\n"
            f"    {-PREMEMOISED_INT_MIN}",

            integer_data,

            "/// The maximum magnitude of a statically memoised fraction term (numerator or denominator).\n"
            "/// This range is inclusive. Numbers with terms outside this range must be dynamically memoised.\n"
            f"    {PREMEMOISED_RAT_MAP_MAX}",

            cnt_predef_rational,

            predef_rational,
            
            rational_map,

            "/// The total number of statically memoised nodes\n"
            f"    {NUM_NODES}",

            "/// List of all statically memoised nodes in order of index\n"
            f"{nodes_str}",

            unary_types_str,
            unary_cases_str,
            unary_instantiation_str,

            binary_types,
            binary_cases,
            binary_cases_commutative,
            binary_cases_anticommutative,
            binary_instantiation,

            nary_types,
            nary_cases,
            nary_cases_commutative,
            nary_cases_anticommutative,
            nary_instantiation,
        ]

        return contents

    generation_task = CodegenTask(
        do_gen,
        outputs=outputs,
        inputs=[Path("node_types.csv")])
    generation_task.run()


if __name__ == "__main__":
    main()
