"""Run the real Sandbox with a deadline, without touching user ImGui settings."""

import subprocess
import sys
import tempfile


def main(binary):
    with tempfile.TemporaryDirectory(prefix="hazel-smoke-") as workdir:
        try:
            result = subprocess.run(
                [binary, "--smoke-test", "--frames", "10"],
                cwd=workdir, stdout=subprocess.PIPE, text=True, timeout=60,
            )
        except subprocess.TimeoutExpired:
            sys.exit("Hazel: Sandbox timed out after 60 seconds")
        print(result.stdout, end="")
        if result.returncode:
            sys.exit(f"Hazel: Sandbox exited with status {result.returncode}")
        if "Hazel: smoke test passed (10 frames)" not in result.stdout.splitlines():
            sys.exit("Hazel: missing frame completion marker")


if __name__ == "__main__":
    main(sys.argv[1])
