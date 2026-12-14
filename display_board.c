#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "structs.h"

#ifndef FILE_DOCTORS
#define FILE_DOCTORS "doctors.dat"
#endif

#ifndef FILE_BEDS
#define FILE_BEDS "beds.dat"
#endif

#ifndef FILE_APPOINTMENTS
#define FILE_APPOINTMENTS "appointments.dat"
#endif

#ifndef FILE_PATIENTS
#define FILE_PATIENTS "patients.dat"
#endif

typedef struct {
    char id[32];
    char name[100];
    char specialization[100];
    char schedule[120];
    char room[32];
} BoardDoctorRecord;

typedef struct {
    char bedId[32];
    char wardType[40];
    int isOccupied;
    char patientId[32];
} BoardBedRecord;

typedef struct {
    char token[24];
    char patientId[32];
    char patientName[100];
    char doctorName[100];
    char timeSlot[64];
} BoardAppointmentRecord;

static void print_banner_line_db(char ch, int width) {
    for (int i = 0; i < width; i++) {
        putchar(ch);
    }
    putchar('\n');
}

void display_hospital_header(void) {
    printf("\n");
    print_banner_line_db('=', 60);
    printf("   LOGIC 3 - HOSPITAL MANAGEMENT SYSTEM (CSE 1290)\n");
    print_banner_line_db('=', 60);
}

void view_doctor_schedule(void) {
    display_hospital_header();
    printf("                  DOCTOR SCHEDULE BOARD\n");
    print_banner_line_db('-', 60);

    FILE *fp = fopen(FILE_DOCTORS, "rb");
    if (!fp) {
        printf("No doctor schedule records found yet.\n");
        print_banner_line_db('-', 60);
        return;
    }

    BoardDoctorRecord doc;
    int count = 0;

    while (fread(&doc, sizeof(BoardDoctorRecord), 1, fp) == 1) {
        count++;
        printf("%d. Dr. %-20s | Spec: %-15s\n", count, doc.name, doc.specialization);
        printf("   ID: %-10s | Room: %-10s | Schedule: %s\n", doc.id, doc.room, doc.schedule);
        print_banner_line_db('-', 60);
    }

    fclose(fp);

    if (count == 0) {
        printf("No doctors available in schedule.\n");
        print_banner_line_db('-', 60);
    }
}

void list_doctors(void) {
    view_doctor_schedule();
}

void view_bed_availability(void) {
    display_hospital_header();
    printf("                WARD / CABIN / ICU BOARD\n");
    print_banner_line_db('-', 60);

    FILE *fp = fopen(FILE_BEDS, "rb");
    if (!fp) {
        printf("No bed setup records found yet.\n");
        print_banner_line_db('-', 60);
        return;
    }

    BoardBedRecord bed;
    int total = 0, available = 0, occupied = 0;

    while (fread(&bed, sizeof(BoardBedRecord), 1, fp) == 1) {
        total++;
        if (bed.isOccupied) {
            occupied++;
            printf("[OCCUPIED]  Bed: %-10s | Type: %-12s | Patient: %s\n",
                   bed.bedId, bed.wardType, bed.patientId);
        } else {
            available++;
            printf("[AVAILABLE] Bed: %-10s | Type: %-12s\n",
                   bed.bedId, bed.wardType);
        }
    }

    fclose(fp);

    print_banner_line_db('-', 60);
    if (total == 0) {
        printf("No beds configured yet.\n");
    } else {
        printf("Total Beds: %d | Available: %d | Occupied: %d\n", total, available, occupied);
    }
    print_banner_line_db('-', 60);
}

void view_appointments(void) {
    display_hospital_header();
    printf("               APPOINTMENT DISPLAY BOARD\n");
    print_banner_line_db('-', 60);

    FILE *fp = fopen(FILE_APPOINTMENTS, "rb");
    if (!fp) {
        printf("No appointments found yet.\n");
        print_banner_line_db('-', 60);
        return;
    }

    BoardAppointmentRecord app;
    int count = 0;

    while (fread(&app, sizeof(BoardAppointmentRecord), 1, fp) == 1) {
        count++;
        printf("%d. Token: %-8s | Patient: %-18s (ID: %s)\n",
               count, app.token, app.patientName, app.patientId);
        printf("   Doctor: %-18s | Time: %s\n", app.doctorName, app.timeSlot);
        print_banner_line_db('-', 60);
    }

    fclose(fp);

    if (count == 0) {
        printf("No scheduled appointments.\n");
        print_banner_line_db('-', 60);
    }
}

void view_hospital_reports(void) {
    display_hospital_header();
    printf("                HOSPITAL SUMMARY REPORT\n");
    print_banner_line_db('-', 60);

    int patientCount = 0;
    FILE *fpP = fopen(FILE_PATIENTS, "rb");
    if (fpP) {
        Patient p;
        while (fread(&p, sizeof(Patient), 1, fpP) == 1) {
            patientCount++;
        }
        fclose(fpP);
    }

    int appCount = 0;
    FILE *fpA = fopen(FILE_APPOINTMENTS, "rb");
    if (fpA) {
        BoardAppointmentRecord app;
        while (fread(&app, sizeof(BoardAppointmentRecord), 1, fpA) == 1) {
            appCount++;
        }
        fclose(fpA);
    }

    printf("Total Registered Patients : %d\n", patientCount);
    printf("Total Appointment Entries : %d\n", appCount);
    print_banner_line_db('-', 60);
}
