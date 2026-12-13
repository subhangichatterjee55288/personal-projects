import json
import os


class ComplianceEngine:

    def __init__(self,
                 standards_dir='compliance/standards',
                 reports_dir='reports'):

        self.standards_dir = standards_dir
        self.reports_dir = reports_dir

    def _load_json(self, path):
        if not os.path.exists(path):
            return {}

        with open(path, 'r', encoding='utf-8') as f:
            return json.load(f)

    def load_standard(self, name):

        path = os.path.join(
            self.standards_dir,
            f'{name}.json'
        )

        return self._load_json(path)

    def evaluate_iso26262(self):

        score = 0
        max_score = 0

        findings = []

        coverage = self._load_json(
            os.path.join(
                self.reports_dir,
                'coverage_report.json'
            )
        )

        risk = self._load_json(
            os.path.join(
                self.reports_dir,
                'risk_report.json'
            )
        )

        checklist = self._load_json(
            os.path.join(
                self.reports_dir,
                'checklists',
                'checklist_report.json'
            )
        )

        rules = self.load_standard(
            'iso26262'
        )

        for rule in rules:

            max_score += rule['weight']

            passed = False

            if 'coverage_report' in rule['evidence']:
                passed = bool(coverage)

            if 'risk_report' in rule['evidence']:
                passed = bool(risk)

            if 'checklist_report' in rule['evidence']:
                passed = bool(checklist)

            if passed:
                score += rule['weight']

            findings.append({
                'id': rule['id'],
                'title': rule['title'],
                'passed': passed,
                'weight': rule['weight']
            })

        pct = round(
            score * 100 / max(max_score, 1),
            1
        )

        return {
            'framework': 'ISO26262',
            'score': pct,
            'passed': score,
            'max_score': max_score,
            'findings': findings
        }

    def save_report(self):

        report = {
            'iso26262': self.evaluate_iso26262()
        }

        path = os.path.join(
            self.reports_dir,
            'compliance_report.json'
        )

        with open(path, 'w', encoding='utf-8') as f:
            json.dump(
                report,
                f,
                indent=2
            )

        return path