#!/bin/bash
# Uso: ./testar.sh <num_robot> <exp> <gui|-gui|video> [pasta_saida] [holo|diff] [PCCEEV2|PCCEE]
# Os parâmetros opcionais após $3 podem ser passados em qualquer ordem.

num_robot="$1"
exp="$2"
mode="$3"

video=""
GUI="-g"

if [ "$mode" == "video" ]; then
  video="video"
  GUI=""
elif [ "$mode" == "gui" ]; then
  GUI=""
fi

shift 3

var="saidas"
extra_args=()
for arg in "$@"; do
  case "${arg,,}" in
    holo|diff|1|0|true|false|pccee|pcceev2)
      extra_args+=("$arg")
      ;;
    video)
      video="video"
      GUI=""
      ;;
    *)
      var="$arg"
      ;;
  esac
done

export STAGEPATH="$PWD"
echo "$STAGEPATH"
echo "$video"
mkdir -p "${var}/worlds" "${var}/nRobots${num_robot}"
./createScenario "${var}/worlds/automatic_${num_robot}_${exp}" "${num_robot}" "${exp}" ${video} "${var}" "${extra_args[@]}"
echo "automatic_${num_robot}_${exp}.world"
echo "Startando stage"
stage $GUI "${var}/worlds/automatic_${num_robot}_${exp}.world"
