#!/usr/bin/env bash

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

bash "${SCRIPT_DIR}/lab_01_elaboration/run.sh"
bash "${SCRIPT_DIR}/lab_02_synthesis/run.sh"
bash "${SCRIPT_DIR}/lab_03_post_synthesis/run.sh"
bash "${SCRIPT_DIR}/lab_04_dft/run.sh"
bash "${SCRIPT_DIR}/lab_05_post_dft/run.sh"
