#!/bin/bash

if [ "$#" -lt 1 ]; then
  echo "Usage: $0 <path/to/ameba-rtos-sdk>"
  exit 1
fi

PATH_TO_AMEBA_RTOS_MATTER="$PWD"
PATH_TO_AMEBA_RTOS_MATTER_SCRIPTS="$PATH_TO_AMEBA_RTOS_MATTER/tools/scripts"

cd $1
PATH_TO_AMEBA_RTOS="$PWD"
AMEBA_RTOS_VERSION_HEADER="$PATH_TO_AMEBA_RTOS/component/soc/common/include/ameba_rtos_version.h"

if [ ! -f "$AMEBA_RTOS_VERSION_HEADER" ]; then
    echo "[ERROR] Ameba RTOS version header not found: $AMEBA_RTOS_VERSION_HEADER"
    return 1
fi

AMEBA_RTOS_VERSION_MAJOR=$(awk '/^#define[[:space:]]+AMEBA_RTOS_VERSION_MAJOR[[:space:]]+[0-9]+/ {print $3; exit}' "$AMEBA_RTOS_VERSION_HEADER")
AMEBA_RTOS_VERSION_MINOR=$(awk '/^#define[[:space:]]+AMEBA_RTOS_VERSION_MINOR[[:space:]]+[0-9]+/ {print $3; exit}' "$AMEBA_RTOS_VERSION_HEADER")
AMEBA_RTOS_VERSION_PATCH=$(awk '/^#define[[:space:]]+AMEBA_RTOS_VERSION_PATCH[[:space:]]+[0-9]+/ {print $3; exit}' "$AMEBA_RTOS_VERSION_HEADER")

if [ -z "$AMEBA_RTOS_VERSION_MAJOR" ] || [ -z "$AMEBA_RTOS_VERSION_MINOR" ] || [ -z "$AMEBA_RTOS_VERSION_PATCH" ]; then
    echo "[ERROR] Failed to parse Ameba RTOS version from: $AMEBA_RTOS_VERSION_HEADER"
    return 1
fi

AMEBA_RTOS_VERSION="${AMEBA_RTOS_VERSION_MAJOR}.${AMEBA_RTOS_VERSION_MINOR}.${AMEBA_RTOS_VERSION_PATCH}"
AMEBARTOS_VERSION="AMEBARTOS_V${AMEBA_RTOS_VERSION_MAJOR}_${AMEBA_RTOS_VERSION_MINOR}"

echo "Detected Ameba RTOS version: $AMEBA_RTOS_VERSION"

case "$AMEBARTOS_VERSION" in
    AMEBARTOS_V1_3|AMEBARTOS_V1_2|AMEBARTOS_V1_1)
        ;;
    *)
        echo "[ERROR] Unsupported Ameba RTOS version: $AMEBA_RTOS_VERSION ($AMEBARTOS_VERSION)"
        return 1
        ;;
esac

echo "AMEBARTOS_VERSION: $AMEBARTOS_VERSION"

cd ../connectedhomeip
PATH_TO_CONNECTEDHOMEIP="$PWD"

MATTER_ENV_SCRIPT="$PATH_TO_AMEBA_RTOS_MATTER/matter_env.sh"

environment_scripts=(
  "$PATH_TO_CONNECTEDHOMEIP/scripts/bootstrap.sh"
  "$PATH_TO_AMEBA_RTOS/env.sh"
  "$PATH_TO_CONNECTEDHOMEIP/scripts/activate.sh"
)

create_matter_env_script(){
  echo "Creating matter_env.sh"

  echo '#!/bin/bash' > "$MATTER_ENV_SCRIPT"
  echo '' >> "$MATTER_ENV_SCRIPT"

  for file_path in "${environment_scripts[@]}"; do
    if [ -e "$file_path" ]; then
      echo "File $file_path exist."
      if [[ "$file_path" == *"bootstrap.sh" ]]; then
        echo "# Connectedhomeip Env Bootstrap" >> "$MATTER_ENV_SCRIPT"
        echo "if [ -d \"$PATH_TO_CONNECTEDHOMEIP/.environment\" ]; then" >> "$MATTER_ENV_SCRIPT"
        echo "  echo \"$PATH_TO_CONNECTEDHOMEIP/.environment exist, skipping bootstrap...\"" >> "$MATTER_ENV_SCRIPT"
        echo "else" >> "$MATTER_ENV_SCRIPT"
        echo "  cd \"$PATH_TO_CONNECTEDHOMEIP\"" >> "$MATTER_ENV_SCRIPT"
        echo "  git submodule sync" >> "$MATTER_ENV_SCRIPT"
        echo "  git submodule update --init --recursive" >> "$MATTER_ENV_SCRIPT"
        echo "  source \"$file_path\"" >> "$MATTER_ENV_SCRIPT"
        echo "  pip install -r \"$PATH_TO_AMEBA_RTOS/tools/requirements.txt\"" >> "$MATTER_ENV_SCRIPT"
        echo "  deactivate" >> "$MATTER_ENV_SCRIPT"
        echo "fi" >> "$MATTER_ENV_SCRIPT"
      elif [[ "$file_path" == *"activate.sh" ]]; then
        echo "# Connectedhomeip Env Activate" >> "$MATTER_ENV_SCRIPT"
        echo "cd \"$PATH_TO_CONNECTEDHOMEIP\"" >> "$MATTER_ENV_SCRIPT"
        echo "source \"$file_path\"" >> "$MATTER_ENV_SCRIPT"
      else # env.sh
        echo "# Ameba Env Activate" >> "$MATTER_ENV_SCRIPT"
        echo "cd \"$PATH_TO_AMEBA_RTOS\"" >> "$MATTER_ENV_SCRIPT"
        echo "source \"$file_path\"" >> "$MATTER_ENV_SCRIPT"
      fi
      echo '' >> "$MATTER_ENV_SCRIPT"
    else
      echo "File $file_path does not exist."
    fi
  done

  echo "# Additional Environment Configuration" >> "$MATTER_ENV_SCRIPT"
  echo "cd \"$PATH_TO_AMEBA_RTOS_MATTER\"" >> "$MATTER_ENV_SCRIPT"
  echo "echo \"$PATH_TO_AMEBA_RTOS\" > .PATH_TO_AMEBA_RTOS" >> "$MATTER_ENV_SCRIPT"
  echo "export PATH=\"$PATH_TO_AMEBA_RTOS_MATTER_SCRIPTS:\$PATH\"" >> "$MATTER_ENV_SCRIPT"
  echo "chmod u+x \"$PATH_TO_AMEBA_RTOS_MATTER_SCRIPTS\"/matter_*" >> "$MATTER_ENV_SCRIPT"
  echo "source \"$PATH_TO_AMEBA_RTOS_MATTER_SCRIPTS/completion_script/matter_build_proj_completion.bash\"" >> "$MATTER_ENV_SCRIPT"
  echo "source \"$PATH_TO_AMEBA_RTOS_MATTER_SCRIPTS/completion_script/matter_apply_conf_completion.bash\"" >> "$MATTER_ENV_SCRIPT"
  echo "source \"$PATH_TO_AMEBA_RTOS_MATTER_SCRIPTS/completion_script/matter_ota_image_completion.bash\"" >> "$MATTER_ENV_SCRIPT"
}

echo "Configuring Ameba RTOS SDK"

create_matter_env_script

echo "Creating symlink to connectedhomeip"

cd "$PATH_TO_AMEBA_RTOS"

if [ ! -d third_party ];then
    mkdir third_party
else
    rm third_party/connectedhomeip
fi

cd third_party
rm -rf connectedhomeip
ln -s ../../connectedhomeip connectedhomeip

cd "$PATH_TO_AMEBA_RTOS_MATTER"

echo "Matter setup complete, now please run 'source matter_env.sh'! "
