import sqlite3

bad = [
    'main',
    'interactive_mode',
    'interactive_demo',

    'test_ecall_callbacks',
    'test_ecall_test_call',
    'test_msd_print',
    'test_state_strings',

    'ecall_on_error',
    'ecall_on_state_change',
    'ecall_on_msd_status'
]

db = sqlite3.connect("db/nextest_cache.db")

for fn in bad:
    db.execute(
        "DELETE FROM functions WHERE fn_name=?",
        (fn,)
    )

db.commit()

print("Deleted", len(bad), "bad entries")