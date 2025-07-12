#!/bin/bash

IP= # PUT IP HERE
OFFICE= # PUT OFFICE NUMBER HERE (probably in the form <building number>/<floor number>-<corridor letter><office number>)
INFLUXDB_TOKEN= # PUT INFLUXDB TOKEN HERE

while read -r line; do
	if [[ ! -z "$line" ]]; then
		if [[ "$line" =~ "Failed to read from DHT sensor!" ]]; then
			echo "Failed to read for DHT sensor!"
		else
			curl -X POST --data-binary "temp,office=$OFFICE $line $(date +%s)" \
			-H "Authorization: Token $INFLUXDB_TOKEN" \
			-H "Content-Type: text/plain; charset=utf-8" \
			-H "Accept: application/json" \
			"http://$IP:8086/api/v2/write?bucket=temp\&org=batman\&precision=s;"
		fi
	fi
done < /dev/ttyUSB0
