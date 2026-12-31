import unittest
from pathlib import Path

import yaml


WORKFLOWS = Path(__file__).resolve().parents[2] / ".github" / "workflows"


def load_workflow(name: str) -> dict:
    with (WORKFLOWS / name).open(encoding="utf-8") as stream:
        return yaml.load(stream, Loader=yaml.BaseLoader)


class UnsignedReleaseWorkflowTest(unittest.TestCase):
    def setUp(self) -> None:
        self.workflow = load_workflow("release-windows-unsigned.yml")
        self.jobs = self.workflow["jobs"]

    def test_only_starts_by_hand_from_the_default_branch(self) -> None:
        self.assertEqual(list(self.workflow["on"]), ["workflow_dispatch"])
        self.assertIn("github.event.repository.default_branch", self.jobs["resolve"]["if"])
        self.assertEqual(self.jobs["build"]["needs"], "resolve")

    def test_build_needs_no_vibepollo_secret(self) -> None:
        build = self.jobs["build"]
        self.assertNotIn("secrets", build)
        for option in (
            "require_signpath_signing",
            "require_truehdr_runtime",
            "publish_symbols",
            "upload_symbols_artifact",
            "use_self_hosted",
        ):
            self.assertEqual(build["with"][option], "false", option)

    def test_build_inputs_exist_in_the_reusable_workflow(self) -> None:
        declared = load_workflow("ci-windows.yml")["on"]["workflow_call"]["inputs"]
        given = self.jobs["build"]["with"]
        self.assertLessEqual(set(given), set(declared))
        self.assertLessEqual({k for k, v in declared.items() if v["required"] == "true"}, set(given))

    def test_only_the_draft_job_can_write_and_it_never_publishes(self) -> None:
        self.assertEqual(self.workflow["permissions"], {})
        self.assertEqual(
            [name for name, job in self.jobs.items() if "write" in job["permissions"].values()], ["draft"]
        )
        script = self.jobs["draft"]["steps"][-1]["run"]
        self.assertIn("--draft --verify-tag", script)
        self.assertNotIn("--draft=false", script)
        self.assertNotIn("gh release edit", script)


if __name__ == "__main__":
    unittest.main()
