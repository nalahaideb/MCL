FROM python:3.12-slim

RUN apt-get update \
 && apt-get install -y --no-install-recommends g++ make \
 && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY requirements.txt .
RUN pip install --no-cache-dir -r requirements.txt

COPY Makefile .
COPY src ./src
COPY scripts ./scripts
COPY data ./data
RUN make

# default: cluster the sample graph and render out/graph.png
# override, e.g.: docker run --rm -v "$PWD/out:/app/out" mcl make demo INPUT=data/fb_ntwk_mini.txt
CMD ["make", "demo"]
