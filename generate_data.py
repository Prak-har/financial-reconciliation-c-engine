import pandas as pd
import random
import numpy as np

print("Generating 1,000,000 rows... (this might take 10-15 seconds)")

num_rows = 1_000_000

# 1. Generate 1 Million IDs and random statuses
ids = [f"TXN_{i}" for i in range(1, num_rows + 1)]
statuses = ["SUCCESS", "FAILED", "PENDING"]
system_statuses = [random.choice(statuses) for _ in range(num_rows)]

# 2. Save the master database (system_db.csv)
df_system = pd.DataFrame({
    "transaction_id": ids,
    "status": system_statuses,
    "amount": np.random.uniform(10.0, 500.0, num_rows).round(2)
})
df_system.to_csv("system_db.csv", index=False)
print("✅ Created system_db.csv (1 Million Rows)")

# 3. Copy the statuses for the user file and plant exactly 3 fake errors
user_statuses = system_statuses.copy()

# Plant errors at random spots
user_statuses[15000] = "ERROR_1"
user_statuses[500000] = "ERROR_2"
user_statuses[999999] = "ERROR_3"

df_user = pd.DataFrame({
    "transaction_id": ids,
    "status": user_statuses,
    "user_name": ["TestUser"] * num_rows
})

# 4. SHUFFLE the user data completely so C++ actually has to sort it!
print("Shuffling user data so the C++ sorter has to work hard...")
df_user = df_user.sample(frac=1).reset_index(drop=True)
df_user.to_csv("user_upload.csv", index=False)

print("✅ Created user_upload.csv (Shuffled, with 3 mismatches)")
print("🚀 Ready for the ultimate stress test!")