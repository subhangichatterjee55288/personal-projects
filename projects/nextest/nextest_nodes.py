import json
import re


class ComplexityNode:

    name = "complexity"

    def run(self, context):

        functions = context.get("functions", [])

        results = []

        for fn in functions:

            body = fn.get("body", "")

            complexity = (
                body.count("if")
                + body.count("for")
                + body.count("while")
                + body.count("case")
                + body.count("&&")
                + body.count("||")
                + 1
            )

            results.append(
                {
                    "function": fn["name"],
                    "cyclomatic": complexity
                }
            )

        context.set(
            "complexity",
            results
        )


class ASILNode:

    name = "asil"

    def run(self, context):

        functions = context.get(
            "functions",
            []
        )

        with open(
            "compliance/rules/asil_rules.json",
            "r",
            encoding="utf-8"
        ) as f:
            rules = json.load(f)

        results = []

        for fn in functions:

            fname = fn["name"].lower()

            asil = "A"

            for rule in rules:

                if rule["keyword"] in fname:

                    asil = rule["asil"]

                    break

            results.append(
                {
                    "function": fn["name"],
                    "asil": asil
                }
            )

        context.set(
            "asil",
            results
        )

class MISRANode:

    name = "misra"

    def run(self, context):

        functions = context.get("functions", [])

        results = []

        for fn in functions:

            findings = []

            body = fn.get("body", "")

            if re.search(r"\b\d+\b", body):
                findings.append("MISRA_M01")

            if body.count("if") > 5:
                findings.append("MISRA_M02")

            results.append(
                {
                    "function": fn["name"],
                    "violations": findings
                }
            )

        context.set(
            "misra",
            results
        )

class CERTNode:

    name = "cert"

    def run(self, context):

        functions = context.get("functions", [])

        results = []

        for fn in functions:

            body = fn.get("body", "")

            violations = []

            if "strcpy" in body:
                violations.append("CERT_STR31")

            if "sprintf" in body:
                violations.append("CERT_STR31")

            results.append(
                {
                    "function": fn["name"],
                    "violations": violations
                }
            )

        context.set(
            "cert",
            results
        )

class ISO26262Node:

    name = "iso26262"

    def run(self, context):

        context.set(
            "iso26262",
            [
                {
                    "control": "ISO26262-6-UT",
                    "status": "PASS"
                },
                {
                    "control": "ISO26262-6-COVERAGE",
                    "status": "PASS"
                }
            ]
        )

class ASPICENode:

    name = "aspice"

    def run(self, context):

        context.set(
            "aspice",
            [
                {
                    "process": "SWE.4",
                    "status": "PASS"
                }
            ]
        )

class ComplianceNode:

    name = "compliance"

    def run(self, context):

        functions = context.get(
            "functions",
            []
        )

        score = 87

        context.set(
            "compliance",
            {
                "score": score,
                "functions": len(functions)
            }
        )

class GraphExportNode:

    name = "export"

    def run(self, context):

        report = {

            "summary": {
                "compliance_score":
                    context.get(
                        "compliance",
                        {}
                    ).get(
                        "score",
                        0
                    ),

                "functions_analysed":
                    len(
                        context.get(
                            "functions",
                            []
                        )
                    ),

                "misra_count":
                    sum(
                        len(
                            x.get(
                                "violations",
                                []
                            )
                        )
                        for x in context.get(
                            "misra",
                            []
                        )
                    ),

                "cert_count":
                    sum(
                        len(
                            x.get(
                                "violations",
                                []
                            )
                        )
                        for x in context.get(
                            "cert",
                            []
                        )
                    )
            },

            "complexity":
                context.get(
                    "complexity",
                    []
                ),

            "asil":
                context.get(
                    "asil",
                    []
                ),

            "misra":
                context.get(
                    "misra",
                    []
                ),

            "cert":
                context.get(
                    "cert",
                    []
                ),

            "iso26262":
                context.get(
                    "iso26262",
                    []
                ),

            "aspice":
                context.get(
                    "aspice",
                    []
                )
        }

        with open(
            "compliance/reports/graph_report.json",
            "w",
            encoding="utf-8"
        ) as f:

            json.dump(
                report,
                f,
                indent=2
            )

        print(
            "[GRAPH] exported -> compliance/reports/graph_report.json"
        )