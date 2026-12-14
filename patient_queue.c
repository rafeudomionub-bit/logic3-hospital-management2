#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "structs.h"

#ifndef FILE_PATIENTS
#define FILE_PATIENTS "patients.dat"
#endif

#ifndef FILE_APPOINTMENTS
#define FILE_APPOINTMENTS "appointments.dat"
#endif

typedef struct {
    char id[32];
    char name[100];
    int age;
    char gender[24];
    char phone[32];
    int active;
} QueuePatientRecord;

typedef struct {
    char token[24];
    char patientId[32];
    char patientName[100];
    char doctorName[100];
    char timeSlot[64];
} QueueAppointmentRecord;

static void trim_nl_pq(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[--n] = '\0';
    }
}

static void read_line_pq(const char *prompt, char *buf, size_t sz) {
    printf("%s", prompt);
    if (fgets(buf, (int)sz, stdin) != NULL) {
        trim_nl_pq(buf);
    } else if (sz > 0) {
        buf[0] = '\0';
    }
}

static int read_int_pq(const char *prompt, int lo, int hi) {
    char line[64];
    int v;
    while (1) {
        printf("%s", prompt);
        if (fgets(line, sizeof(line), stdin) != NULL && sscanf(line, "%d", &v) == 1) {
            if (v >= lo && v <= hi) {
                return v;
            }
        }
        printf("Invalid input! Enter a number between %d and %d.\n", lo, hi);
    }
}

void register_patient(void) {
    QueuePatientRecord rec;
    memset(&rec, 0, sizeof(QueuePatientRecord));

    printf("\n=== REGISTER PATIENT ===\n");
    read_line_pq("Enter Patient ID: ", rec.id, sizeof(rec.id));
    if (strlen(rec.id) == 0) {
        printf("Patient ID cannot be empty.\n");
        return;
    }

    read_line_pq("Enter Full Name: ", rec.name, sizeof(rec.name));
    if (strlen(rec.name) == 0) {
        printf("Full Name cannot be empty.\n");
        return;
    }

    rec.age = read_int_pq("Enter Age: ", 0, 130);
    read_line_pq("Enter Gender (Male/Female/Other): ", rec.gender, sizeof(rec.gender));
    read_line_pq("Enter Phone Number: ", rec.phone, sizeof(rec.phone));
    rec.active = 1;

    FILE *fp = fopen(FILE_PATIENTS, "ab");
    if (!fp) {
        printf("Error: Cannot open %s for writing.\n", FILE_PATIENTS);
        return;
    }

    if (fwrite(&rec, sizeof(QueuePatientRecord), 1, fp) == 1) {
        printf("Patient registered successfully! (ID: %s | Name: %s)\n", rec.id, rec.name);
    } else {
        printf("Error: Failed to save patient record.\n");
    }

    fclose(fp);
}

void search_patient(void) {
    char query[100];
    printf("\n=== SEARCH PATIENT ===\n");
    read_line_pq("Enter Patient ID or Name: ", query, sizeof(query));
    if (strlen(query) == 0) {
        printf("Search input cannot be empty.\n");
        return;
    }

    FILE *fp = fopen(FILE_PATIENTS, "rb");
    if (!fp) {
        printf("No patient records found.\n");
        return;
    }

    QueuePatientRecord rec;
    int found = 0;
    while (fread(&rec, sizeof(QueuePatientRecord), 1, fp) == 1) {
        if (strcmp(rec.id, query) == 0 || strstr(rec.name, query) != NULL) {
            found++;
            printf("\nID: %s | Name: %s | Age: %d | Gender: %s | Phone: %s | Status: %s\n",
                   rec.id, rec.name, rec.age, rec.gender, rec.phone,
                   rec.active ? "Active" : "Archived");
        }
    }

    fclose(fp);
    if (found == 0) {
        printf("No matching patient found for '%s'.\n", query);
    }
}

void update_or_archive_patient(void) {
    char targetId[32];
    printf("\n=== UPDATE / ARCHIVE PATIENT ===\n");
    read_line_pq("Enter Patient ID: ", targetId, sizeof(targetId));
    if (strlen(targetId) == 0) {
        printf("Patient ID cannot be empty.\n");
        return;
    }

    FILE *fp = fopen(FILE_PATIENTS, "r+b");
    if (!fp) {
        printf("No patient database found.\n");
        return;
    }

    QueuePatientRecord rec;
    int updated = 0;
    while (fread(&rec, sizeof(QueuePatientRecord), 1, fp) == 1) {
        if (strcmp(rec.id, targetId) == 0) {
            printf("Found: %s (Current Status: %s)\n", rec.name, rec.active ? "Active" : "Archived");
            printf("1. Update Phone Number\n");
            printf("2. Archive Patient\n");
            printf("3. Restore / Activate Patient\n");
            int act = read_int_pq("Select action (1-3): ", 1, 3);

            if (act == 1) {
                read_line_pq("Enter New Phone: ", rec.phone, sizeof(rec.phone));
            } else if (act == 2) {
                rec.active = 0;
            } else if (act == 3) {
                rec.active = 1;
            }

            fseek(fp, -(long)sizeof(QueuePatientRecord), SEEK_CUR);
            fwrite(&rec, sizeof(QueuePatientRecord), 1, fp);
            updated = 1;
            printf("Patient record updated successfully.\n");
            break;
        }
    }

    fclose(fp);
    if (!updated) {
        printf("Patient ID '%s' not found.\n", targetId);
    }
}

void book_appointment_and_queue(void) {
    QueueAppointmentRecord app;
    memset(&app, 0, sizeof(QueueAppointmentRecord));

    printf("\n=== BOOK APPOINTMENT & QUEUE ===\n");
    read_line_pq("Enter Token Number (e.g. T-01): ", app.token, sizeof(app.token));
    read_line_pq("Enter Patient ID: ", app.patientId, sizeof(app.patientId));
    read_line_pq("Enter Patient Name: ", app.patientName, sizeof(app.patientName));
    read_line_pq("Enter Doctor Name: ", app.doctorName, sizeof(app.doctorName));
    read_line_pq("Enter Time Slot (e.g. 10:00 AM): ", app.timeSlot, sizeof(app.timeSlot));

    if (strlen(app.patientName) == 0 || strlen(app.doctorName) == 0) {
        printf("Error: Patient Name and Doctor Name are required.\n");
        return;
    }

    if (strlen(app.token) == 0) {
        snprintf(app.token, sizeof(app.token), "T-GEN");
    }

    FILE *fp = fopen(FILE_APPOINTMENTS, "ab");
    if (!fp) {
        printf("Error: Cannot open %s for writing.\n", FILE_APPOINTMENTS);
        return;
    }

    if (fwrite(&app, sizeof(QueueAppointmentRecord), 1, fp) == 1) {
        printf("Appointment booked! Token: %s | Patient: %s | Doctor: %s\n",
               app.token, app.patientName, app.doctorName);
    } else {
        printf("Error: Failed to save appointment.\n");
    }

    fclose(fp);
}

void call_next_patient_in_queue(void) {
    FILE *fp = fopen(FILE_APPOINTMENTS, "rb");
    if (!fp) {
        printf("\nNo patients waiting in queue.\n");
        return;
    }

    QueueAppointmentRecord first, rest;
    if (fread(&first, sizeof(QueueAppointmentRecord), 1, fp) != 1) {
        fclose(fp);
        printf("\nQueue is empty.\n");
        return;
    }

    printf("\n=== CALLING NEXT PATIENT ===\n");
    printf("Token       : %s\n", first.token);
    printf("Patient ID  : %s\n", first.patientId);
    printf("Patient Name: %s\n", first.patientName);
    printf("Doctor      : %s\n", first.doctorName);
    printf("Time Slot   : %s\n", first.timeSlot);

    FILE *tmp = fopen("appointments_tmp.dat", "wb");
    if (!tmp) {
        fclose(fp);
        printf("Error updating queue.\n");
        return;
    }

    while (fread(&rest, sizeof(QueueAppointmentRecord), 1, fp) == 1) {
        fwrite(&rest, sizeof(QueueAppointmentRecord), 1, tmp);
    }

    fclose(fp);
    fclose(tmp);

    remove(FILE_APPOINTMENTS);
    rename("appointments_tmp.dat", FILE_APPOINTMENTS);
}
