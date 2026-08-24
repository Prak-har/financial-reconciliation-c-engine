# Stage 1: compile the Linux C++ backend
FROM python:3.11-slim AS builder

RUN apt-get update \
    && apt-get install -y --no-install-recommends g++ \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /build
COPY backend.cpp csvsorter.hpp ./
RUN g++ -std=c++17 -O2 -pthread backend.cpp -o backend

# Stage 2: run FastAPI with the compiled backend
FROM python:3.11-slim AS runtime

WORKDIR /app
COPY requirements.txt ./
RUN pip install --no-cache-dir -r requirements.txt

COPY --from=builder /build/backend ./backend
COPY app.py system_db.csv ./

EXPOSE 8000

CMD ["uvicorn", "app:app", "--host", "0.0.0.0", "--port", "8000"]
