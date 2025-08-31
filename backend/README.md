# Backend

## Dev

Create venv and install dependencies:

```
python -m venv .venv
. .venv/Scripts/activate
pip install -e .[dev]
```

Run:

```
uvicorn src.app:app --reload
```

Test:

```
pytest
```
