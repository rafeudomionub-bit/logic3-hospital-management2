#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "structs.h"

#ifndef FILE_PATIENT_ACCOUNTS
#define FILE_PATIENT_ACCOUNTS "patient_accounts.dat"
#endif

#ifndef FILE_OPD_RECORDS
#define FILE_OPD_RECORDS "opd_records.dat"
#endif

extern void book_appointment_and_queue(void);
extern void view_doctor_schedule(void);
extern void view_appointments(void);
extern void view_bed_availability(void);

typedef struct {
    char id[32];
    char fullName[100];
    char phone[32];
    char username[64];
    char password[64];
} PatientAccount;

typedef struct {
    char patientId[32];
    char patientName[100];
    char diagnosis[200];
    char prescription[250];
    char notes[200];
    char doctorName[100];
} OpdRecord;

static void trim_nl_pp(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[--len] = '\0';
    }
}

static void read_line_pp(const char *prompt, char *buf, size_t sz) {
    printf("%s", prompt);
    if (fgets(buf, (int)sz, stdin) != NULL) {
        trim_nl_pp(buf);
    } else if (sz > 0) {
        buf[0] = '\0';
    }
}

static int read_choice_pp(const char *prompt, int lo, int hi) {
    char line[64];
    int v;
    while (1) {
        printf("%s", prompt);
        if (fgets(line, sizeof(line), stdin) != NULL && sscanf(line, "%d", &v) == 1) {
            if (v >= lo && v <= hi) {
                return v;
            }
        }
        printf("Invalid choice! Enter %d to %d.\n", lo, hi);
    }
}

static int patient_exists_pp(const char *id, const char *username) {
    FILE *fp = fopen(FILE_PATIENT_ACCOUNTS, "rb");
    if (!fp) {
        return 0;
    }

    PatientAccount p;
    while (fread(&p, sizeof(PatientAccount), 1, fp) == 1) {
        if (strcmp(p.id, id) == 0 || strcmp(p.username, username) == 0) {
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

static void create_patient_account(PatientAccount *out_acc) {
    PatientAccount acc;
    memset(&acc, 0, sizeof(PatientAccount));

    printf("\n=== CREATE PATIENT ACCOUNT ===\n");
    read_line_pp("Patient ID: ", acc.id, sizeof(acc.id));
    read_line_pp("Full Name: ", acc.fullName, sizeof(acc.fullName));
    read_line_pp("Phone: ", acc.phone, sizeof(acc.phone));
    read_line_pp("Username: ", acc.username, sizeof(acc.username));
    read_line_pp("Password: ", acc.password, sizeof(acc.password));

    if (strlen(acc.id) == 0 || strlen(acc.fullName) == 0 ||
        strlen(acc.username) == 0 || strlen(acc.password) == 0) {
        printf("Error: ID, Name, Username, and Password are required.\n");
        return;
    }

    if (patient_exists_pp(acc.id, acc.username)) {
        printf("Error: Patient ID or Username already exists.\n");
        return;
    }

    FILE *fp = fopen(FILE_PATIENT_ACCOUNTS, "ab");
    if (!fp) {
        printf("Error: Cannot save patient account.\n");
        return;
    }

    if (fwrite(&acc, sizeof(PatientAccount), 1, fp) == 1) {
        printf("Account created successfully!\n");
        if (out_acc) {
            *out_acc = acc;
        }
    } else {
        printf("Error: Failed to write account.\n");
    }

    fclose(fp);
}

static int login_patient_account(PatientAccount *out_acc) {
    char user[64];
    char pass[64];

    printf("\n=== PATIENT LOGIN ===\n");
    read_line_pp("Username: ", user, sizeof(user));
    read_line_pp("Password: ", pass, sizeof(pass));

    FILE *fp = fopen(FILE_PATIENT_ACCOUNTS, "rb");
    if (!fp) {
        printf("No patient accounts found yet. Please create an account first.\n");
        return 0;
    }

    PatientAccount p;
    while (fread(&p, sizeof(PatientAccount), 1, fp) == 1) {
        if (strcmp(p.username, user) == 0 && strcmp(p.password, pass) == 0) {
            if (out_acc) {
                *out_acc = p;
            }
            fclose(fp);
            printf("Welcome, %s!\n", p.fullName);
            return 1;
        }
    }

    fclose(fp);
    printf("Invalid username or password.\n");
    return 0;
}

static void patient_logged_in_menu(const PatientAccount *acc) {
    int ch;
    do {
        printf("\n=== PATIENT MENU (%s) ===\n", acc->fullName);
        printf("1. Book Appointment\n");
        printf("2. View All Schedules\n");
        printf("0. Back\n");
        ch = read_choice_pp("Enter choice (0-2): ", 0, 2);

        if (ch == 1) {
            book_appointment_and_queue();
        } else if (ch == 2) {
            view_doctor_schedule();
            view_appointments();
            view_bed_availability();
        }
    } while (ch != 0);
}

void patient_portal_menu(void) {
    int ch;
    do {
        printf("\n=== PATIENT PORTAL ===\n");
        printf("1. Login\n");
        printf("2. Create Account\n");
        printf("0. Back to Main Menu\n");
        ch = read_choice_pp("Enter choice (0-2): ", 0, 2);

        if (ch == 1) {
            PatientAccount acc;
            if (login_patient_account(&acc)) {
                patient_logged_in_menu(&acc);
            }
        } else if (ch == 2) {
            PatientAccount created;
            memset(&created, 0, sizeof(PatientAccount));
            create_patient_account(&created);
            if (strlen(created.username) > 0) {
                patient_logged_in_menu(&created);
            }
        }
    } while (ch != 0);
}

void add_opp_record(void) {
    OpdRecord rec;
    memset(&rec, 0, sizeof(OpdRecord));

    printf("\n=== ADD OPD RECORD ===\n");
    read_line_pp("Enter Patient ID: ", rec.patientId, sizeof(rec.patientId));
    if (strlen(rec.patientId) == 0) {
        printf("Patient ID cannot be empty.\n");
        return;
    }

    read_line_pp("Enter Patient Name: ", rec.patientName, sizeof(rec.patientName));
    if (strlen(rec.patientName) == 0) {
        snprintf(rec.patientName, sizeof(rec.patientName), "N/A");
    }

    read_line_pp("Enter Doctor Name: ", rec.doctorName, sizeof(rec.doctorName));
    if (strlen(rec.doctorName) == 0) {
        snprintf(rec.doctorName, sizeof(rec.doctorName), "Duty Doctor");
    }

    read_line_pp("Enter Diagnosis: ", rec.diagnosis, sizeof(rec.diagnosis));
    if (strlen(rec.diagnosis) == 0) {
        printf("Diagnosis cannot be empty.\n");
        return;
    }

    read_line_pp("Enter Prescription / Medicines: ", rec.prescription, sizeof(rec.prescription));
    read_line_pp("Enter Advice / Notes: ", rec.notes, sizeof(rec.notes));

    FILE *fp = fopen(FILE_OPD_RECORDS, "ab");
    if (!fp) {
        printf("Error: Unable to open %s for writing.\n", FILE_OPD_RECORDS);
        return;
    }

    if (fwrite(&rec, sizeof(OpdRecord), 1, fp) == 1) {
        printf("OPD record added successfully for Patient ID: %s\n", rec.patientId);
    } else {
        printf("Error: Failed to save OPD record.\n");
    }

    fclose(fp);
}

void view_opp_profile(void) {
    char targetId[32];
    printf("\n=== VIEW OPD PROFILE ===\n");
    read_line_pp("Enter Patient ID: ", targetId, sizeof(targetId));
    if (strlen(targetId) == 0) {
        printf("Patient ID cannot be empty.\n");
        return;
    }

    FILE *fp = fopen(FILE_OPD_RECORDS, "rb");
    if (!fp) {
        printf("No OPD records found yet.\n");
        return;
    }

    OpdRecord rec;
    int count = 0;
    printf("\n----------------------------------------\n");
    printf("Patient ID : %s\n", targetId);
    printf("----------------------------------------\n");

    while (fread(&rec, sizeof(OpdRecord), 1, fp) == 1) {
        if (strcmp(rec.patientId, targetId) == 0) {
            count++;
            printf("Record #%d\n", count);
            printf("  Patient Name : %s\n", rec.patientName);
            printf("  Doctor       : %s\n", rec.doctorName);
            printf("  Diagnosis    : %s\n", rec.diagnosis);
            printf("  Prescription : %s\n", rec.prescription);
            printf("  Notes        : %s\n", rec.notes);
            printf("----------------------------------------\n");
        }
    }

    fclose(fp);

    if (count == 0) {
        printf("No OPD visit history found for Patient ID %s.\n", targetId);
    }
}
