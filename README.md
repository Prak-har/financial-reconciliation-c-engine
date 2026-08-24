# Transaction CSV Comparator and Merge-Sort Benchmark

This project combines a FastAPI service with a C++ backend for comparing large transaction CSV files. It also contains a standalone C++ benchmark that compares a regular recursive merge sort with a threaded merge sort.

The project is designed around a simple idea:

1. A user uploads a CSV file through the API.
2. Python reads the upload and the reference file `system_db.csv` with pandas.
3. Python extracts only `transaction_id` and `status` into temporary, headerless CSV files.
4. Python starts the C++ executable.
5. C++ sorts both transaction lists by transaction ID using a parallel merge sort.
6. C++ performs a linear comparison and reports IDs whose statuses differ.
7. Python parses the C++ JSON and returns it as the HTTP response.

The same directory also contains a separate integer sorting benchmark in `main.cpp`.

## Project Contents

| File | Purpose |
| --- | --- |
| `app.py` | FastAPI application exposing `POST /compare`. |
| `backend.cpp` | C++ transaction loader, sorter orchestration, comparison logic, and JSON output. |
| `csvsorter.hpp` | Header-only generic parallel merge sort used by the transaction backend. |
| `main.cpp` | Generates 100 million random integers and benchmarks serial and parallel sorting. |
| `mergesort.hpp` / `mergesort.cpp` | Recursive, single-threaded merge sort for `vector<int>`. |
| `parallelmergesort.hpp` / `parallelmergesort.cpp` | Thresholded, threaded merge sort for `vector<int>`. |
| `generate_data.py` | Creates one million-row reference and upload CSV files with three planted status mismatches. |
| `system_db.csv` | Reference transaction data, including amount values. |
| `user_upload.csv` | Shuffled sample upload data, including a user name column. |
| `backend.exe` | Existing Windows build of `backend.cpp`, if it matches the current source. |
| `program.exe` | Existing Windows build of the benchmark in `main.cpp`, if it matches the current source. |

Generated files such as `temp_user.csv` and `temp_system.csv` are created only while an API request is running and are deleted afterward.

## Architecture

```text
                         HTTP POST /compare
                                  |
                                  v
                         +----------------+
                         |     app.py     |
                         |   FastAPI API  |
                         +----------------+
                           |            |
             read upload --+            +-- read system_db.csv
                           |            |
                           +-----+------+ 
                                 v
                    pandas selects two columns
                                 |
                                 v
                    temp_user.csv / temp_system.csv
                                 |
                                 v
                     subprocess starts backend.exe
                                 |
                                 v
                         +---------------+
                         |  backend.cpp  |
                         +---------------+
                           |           |
                  load rows |           | load rows
                           v           v
                    user transactions  system transactions
                           |           |
                           +-----+-----+
                                 v
                       parallel merge sort by ID
                                 |
                                 v
                       two-pointer status comparison
                                 |
                                 v
                           JSON response
```

## Requirements

### Runtime requirements

- Windows, because the checked-in commands and `app.py` invoke `backend.exe`.
- Python 3.8 or newer.
- A C++ compiler capable of C++11 or newer. MinGW-w64 `g++` is suitable.
- Enough memory for pandas to load the CSVs and for C++ to hold both transaction vectors.

### Python packages

Install the Python dependencies with:

```powershell
python -m pip install fastapi uvicorn pandas python-multipart
```

`python-multipart` is required by FastAPI for file uploads. `numpy` is also required when using `generate_data.py`; pandas normally installs it as a dependency, but it can be installed explicitly if needed:

```powershell
python -m pip install numpy
```

A virtual environment is recommended:

```powershell
python -m venv .venv
.\.venv\Scripts\Activate.ps1
python -m pip install --upgrade pip
python -m pip install fastapi uvicorn pandas python-multipart numpy
```

If PowerShell blocks activation because of the local execution policy, run the command from Command Prompt instead:

```cmd
.venv\Scripts\activate.bat
```

## Building the C++ Programs

Open PowerShell in this directory. The C++ source uses `std::thread`, so compile with C++11 or newer and enable pthread support when using MinGW.

### Build the API backend

```powershell
g++ -std=c++17 -O2 -pthread backend.cpp -o backend.exe
```

`backend.cpp` includes `csvsorter.hpp`, so no separate compilation unit is needed for the generic sorter.

### Build the sorting benchmark

```powershell
g++ -std=c++17 -O2 -pthread main.cpp mergesort.cpp parallelmergesort.cpp -o program.exe
```

The executable names matter. `app.py` currently starts `./backend.exe`, and the benchmark instructions use `program.exe`.

To confirm that the compiler is available:

```powershell
g++ --version
```

## Running the Benchmark

The benchmark is independent of FastAPI and transaction comparison. It creates two vectors containing 100 million random integers:

- `nums` is sorted using the serial `mergesort` class.
- `nums1` is sorted using the threaded `parallelmergesort` class.
- The elapsed time for each operation is printed in seconds.

Run it with:

```powershell
.\program.exe
```

Expected output has this shape:

```text
standardsort duration <seconds>
parallelsort duration <seconds>
```

The benchmark intentionally allocates and sorts a very large amount of data. It can require substantial RAM and may take a long time depending on the machine. The two vectors are generated independently, so the timings compare implementations under similar random-data conditions but do not validate that both algorithms produce identical output.

## Running the API

The API reads `system_db.csv` using a relative path. Start Uvicorn from the project directory so that the reference file and `backend.exe` can be found:

```powershell
python -m uvicorn app:app --reload
```

The service is then available at:

```text
http://127.0.0.1:8000
```

Interactive API documentation is available at:

```text
http://127.0.0.1:8000/docs
```

### Upload with PowerShell

With the server running in another terminal:

```powershell
curl.exe -X POST http://127.0.0.1:8000/compare -F "user_file=@user_upload.csv"
```

### Upload with Python

```python
import requests

with open("user_upload.csv", "rb") as upload:
    response = requests.post(
        "http://127.0.0.1:8000/compare",
        files={"user_file": ("user_upload.csv", upload, "text/csv")},
    )

print(response.status_code)
print(response.json())
```

Install the optional client dependency first if necessary:

```powershell
python -m pip install requests
```

## API Contract

### Request

- Method: `POST`
- Path: `/compare`
- Content type: `multipart/form-data`
- File field: `user_file`

The uploaded CSV must contain these columns:

```csv
transaction_id,status
TXN_1001,SUCCESS
TXN_1002,FAILED
```

Additional columns are allowed because Python selects only `transaction_id` and `status` before calling C++.

### Reference file

The service always reads `system_db.csv` from the current working directory. It must contain at least:

```csv
transaction_id,status,amount
TXN_1001,SUCCESS,125.50
```

The `amount` column is loaded by pandas but is not compared.

### Success response

```json
{
  "discrepancy_count": 3,
  "mismatched_ids": ["TXN_15001", "TXN_500001", "TXN_1000000"]
}
```

`discrepancy_count` is the number of matching transaction IDs for which the user status and system status are different. `mismatched_ids` contains those transaction IDs.

### Backend error response

If the C++ program does not emit valid JSON, Python returns an object like:

```json
{
  "error": "C++ Backend failed",
  "details": "<stderr output>",
  "stdout": "<stdout output>"
}
```

## End-to-End Workflow

### 1. Read the upload

FastAPI receives the multipart file as `UploadFile`. `pandas.read_csv` reads the file stream into a DataFrame.

### 2. Read the reference data

Python reads `system_db.csv` into a second DataFrame. This is the system-side source of truth for the comparison.

### 3. Normalize the two inputs

Only the `transaction_id` and `status` columns are written to temporary files. Headers are omitted because the C++ loader treats every line as a data row.

The resulting temporary format is:

```text
TXN_1001,SUCCESS
TXN_1002,FAILED
```

### 4. Start C++

Python runs:

```text
./backend.exe temp_user.csv temp_system.csv
```

The first argument is the user file and the second argument is the system file.

### 5. Parse C++ rows

C++ reads each line, splits it at commas, and stores the first two fields in:

```cpp
struct Transaction {
    string id;
    string status;
};
```

Rows with an empty ID are skipped.

### 6. Sort both lists

`CsvParallelMergeSort<Transaction>` recursively divides each vector. Large ranges are divided into two ranges and processed on separate `std::thread` instances. Ranges smaller than the threshold are sorted using `std::sort`.

The comparator uses `Transaction::operator<=`, which compares IDs lexicographically. Therefore IDs are sorted as strings, not as numeric suffixes. For example, `TXN_10` sorts before `TXN_2`.

### 7. Compare with two pointers

Once both vectors are sorted, `backend.cpp` walks them with indexes `i` and `j`:

- Equal IDs: compare statuses, then advance both pointers.
- User ID comes first: advance the user pointer.
- System ID comes first: advance the system pointer.

This is a linear merge-style comparison after sorting.

### 8. Remove temporary files

Python deletes `temp_user.csv` and `temp_system.csv` after the subprocess exits, including when the C++ output is invalid. The cleanup is currently performed after `subprocess.run` returns.

## Generating Fresh Test Data

`generate_data.py` creates one million rows in both files:

```powershell
python generate_data.py
```

It performs these actions:

1. Creates IDs from `TXN_1` through `TXN_1000000`.
2. Assigns each system transaction a random status from `SUCCESS`, `FAILED`, or `PENDING`.
3. Adds a random monetary amount to each system row.
4. Copies the statuses for the user data.
5. Changes three user statuses to `ERROR_1`, `ERROR_2`, and `ERROR_3`.
6. Shuffles the user rows so sorting is required.
7. Writes `system_db.csv` and `user_upload.csv`.

The planted changes are made at zero-based Python positions `15000`, `500000`, and `999999`, which correspond to transaction IDs `TXN_15001`, `TXN_500001`, and `TXN_1000000` before the user rows are shuffled. A comparison of freshly generated files should therefore report three mismatches, assuming no other files are changed.

## Algorithm Details

### Serial integer merge sort

`mergesort` recursively splits the input range until it contains one item, then merges sorted halves into a temporary vector. Its typical complexity is:

- Time: `O(n log n)`
- Additional merge memory: `O(n)` per active merge level in the implementation
- Stack depth: `O(log n)`

### Parallel integer merge sort

`parallelmergesort` uses the same divide-and-merge approach, but for sufficiently large ranges it creates two threads for the left and right halves. Smaller ranges use `std::sort` directly.

The threshold is `12,500,000` elements in `parallelmergesort.cpp`. This limits thread creation and hands smaller work units to the standard library sort.

### Generic CSV parallel merge sort

`csvsorter.hpp` contains the generic version used by the backend. Its threshold is `125,000` elements. It requires the sorted type to support `operator<=`, and `Transaction` provides that operation.

Parallelism is applied during recursive sorting; the merge step for each range is performed by the calling thread after both child threads join.

## Important Current Limitations

These points describe the current implementation and are useful when operating or extending it:

- `app.py` assumes it is launched from the project directory because both `system_db.csv` and `backend.exe` are referenced with relative paths.
- The backend executable name is hard-coded as `backend.exe`, so rebuilding under another name requires changing `app.py`.
- The API does not currently catch missing CSV columns, unreadable files, failed process launches, or nonzero C++ exit codes before attempting to parse output.
- Temporary filenames are fixed. Concurrent requests can overwrite each other or delete another request's temporary files.
- C++ parsing is a simple comma split. Quoted CSV fields containing commas are not supported by `loadData`.
- C++ JSON output does not escape quotes or special characters in IDs. IDs should therefore remain simple unquoted values.
- The comparison checks status only. Amounts, user names, duplicate IDs, IDs present on only one side, and row ordering are not reported as discrepancies.
- If duplicate IDs occur, the two-pointer loop advances one row on each side and does not define duplicate reconciliation semantics.
- The parallel sorter creates threads recursively without a fixed thread pool. Very large or unusually configured workloads may create more threads than is ideal for the machine.
- There are no automated tests currently included in the folder.

## Suggested Verification Checklist

After building the backend:

```powershell
.\backend.exe temp_user.csv temp_system.csv
```

This requires the temporary files to exist, so the normal API workflow is the easiest full-path test. For a generated dataset:

```powershell
python generate_data.py
python -m uvicorn app:app
```

In another terminal:

```powershell
curl.exe -X POST http://127.0.0.1:8000/compare -F "user_file=@user_upload.csv"
```

The generated fixture should return three mismatched IDs. Stop Uvicorn with `Ctrl+C` when finished.

## Development Notes

The project currently has no dependency lockfile, build system, test runner, or configuration file. The simplest repeatable workflow is therefore:

1. Activate a Python virtual environment.
2. Install the Python packages listed above.
3. Rebuild `backend.exe` after C++ changes.
4. Start Uvicorn from the project directory.
5. Upload a CSV through `/compare`.
6. Rebuild and run `program.exe` separately when measuring integer sorting performance.

When changing the CSV contract, update all three places together: the DataFrame column selection in `app.py`, the row parser in `backend.cpp`, and the documented input examples in this README.
