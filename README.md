# Linear ORAM basic implementation

Just as in project description: "The trivial ORAM construction is “Linear ORAM”: To read position ‘i‘, you
construct a secret unit vector with a one at position ‘i’ and take the inner
product with the array A. To write value ‘v‘, add ‘(v - A[i])’ times that unit
vector. It needs no client state, but every access costs O(n) work, so it only
makes sense for small arrays."

## Dependencies

Install all required dependencies using:
```bash
pip install -r requirements.txt
```

## Dataset
The dataset is stored in `data/full_table.csv` (2^24 rows)

| Column | Type | Description |
|-|-|-|
| `bsn` | integer | 9-digit Dutch citizen service number (BSN), unique per row |
| `blood_type` | string  | One of 8 blood types: O+, A+, B+, AB+, O−, A−, B−, AB− |
| `blood_code` | integer | Blood type encoded as 0–7, since `secint` can't hold strings |

To regenerate it (seeded so that the output is reproducible):
```bash
python util/data_generator.py
```

## Running the simulation
To run oram/linear.py, open three separate terminals from the project root & paste these three separate commands:

Terminal 1
```bash
python oram/linear.py -M3 -I0
```

Terminal 2
```bash
python oram/linear.py -M3 -I1
```

Terminal 3
``` bash
python oram/linear.py -M3 -I2
```

## TODOs 
- check bigger datasets (and write down size + time), 
- unit tests ?, 
- simulation of real network (termianls with different-I ids) check here [https://mpyc.readthedocs.io/en/latest/cli.html]
