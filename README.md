# LOGIC 3 — Hospital Management System

A console-based C project for Software Development I. This branch introduces a role-based implementation and stores its records in separate `hms2_*.dat` files so it does not reinterpret the older project's binary data files.

## Roles
- **Admin:** creates staff and doctor accounts, registers patients, manages beds, and reviews hospital-wide appointments, records, and bills.
- **Staff:** registers patients, books appointments, manages bed allocation/discharge, and generates bills.
- **Doctor:** views appointments assigned to their username, looks up a patient using the exact Hospital ID, writes prescriptions, requests tests, and enters results for tests assigned to them.
- **Patient:** signs in using their username or permanent Hospital ID and can view only their own appointments, prescriptions, test records, and bills.

## Demo accounts
All demo passwords initially use `1234`.

| Role | Username | Password | Notes |
|---|---|---|---|
| Admin | `admin` | `1234` | Must change password on first login |
| Doctor | `kasrifreja` | `1234` | Kasrif Reja |
| Doctor | `omiokhan` | `1234` | Omio Khan |
| Patient | `mariumkhanom` | `1234` | Marium Khanom; Hospital ID `HMS-2026-0001` |
| Staff | `nayemmir` | `1234` | Nayem Mir |

Demo accounts and the sample patient are created automatically only when their usernames/IDs do not already exist. Existing passwords are not reset each time the program starts.

## Initial sample beds
- `GEN-101` — General — 800 per day
- `CAB-01` — Cabin — 2500 per day
- `ICU-01` — ICU — 5000 per day

## Build and run
Open `HospitalManagement.cbp` in Code::Blocks and build the project with GCC. The program is standard console C and uses file I/O in the working directory.

## Data files
The new implementation uses:
- `hms2_users.dat`
- `hms2_patients.dat`
- `hms2_appointments.dat`
- `hms2_beds.dat`
- `hms2_prescriptions.dat`
- `hms2_tests.dat`
- `hms2_bills.dat`
- `hms2_audit.log`

Back up these files before manually editing or deleting them. They are binary record files and should only be read by this program version.

## Important classroom-demo security note
This is an educational prototype. Passwords are stored as plain text in local binary files, and the demo password `1234` is intentionally simple. Do not use real patient information or deploy this program in a real hospital. A production system needs vetted password hashing, encryption, stronger authentication, validated audit controls, database transactions, backups, and a proper privacy/security review.

## Scope note
The current console version provides core workflows for accounts, patient registration, appointments, prescriptions, test requests/results, beds, discharge, and bills. It is a student project prototype, not a certified clinical or billing system.
