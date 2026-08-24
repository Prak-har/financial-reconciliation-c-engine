import pandas as pd
import subprocess
import json
import os
from fastapi import FastAPI, UploadFile, File

app = FastAPI()

@app.post("/compare")
async def compare_transactions(user_file: UploadFile = File(...)):
    # 1. Read the uploaded CSV
    df_user = pd.read_csv(user_file.file)
    df_system = pd.read_csv("system_db.csv")

    # 2. Extract ONLY 'transaction_id' and 'status' and save as temp files
    df_user[['transaction_id', 'status']].to_csv('temp_user.csv', index=False, header=False)
    df_system[['transaction_id', 'status']].to_csv('temp_system.csv', index=False, header=False)

    # 3. Call the platform-specific C++ executable
    backend_executable = "./backend.exe" if os.name == "nt" else "./backend"
    result = subprocess.run(
        [backend_executable, "temp_user.csv", "temp_system.csv"],
        capture_output=True, 
        text=True
    )

    # 4. Clean up the temp files
    if os.path.exists('temp_user.csv'): os.remove('temp_user.csv')
    if os.path.exists('temp_system.csv'): os.remove('temp_system.csv')

    # 5. Return the JSON created by C++
    try:
        return json.loads(result.stdout)
    except json.JSONDecodeError:
        return {"error": "C++ Backend failed", "details": result.stderr, "stdout": result.stdout}