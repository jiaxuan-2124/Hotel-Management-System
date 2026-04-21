CREATE TABLE CATEGORY (
    CategoryID VARCHAR(100) PRIMARY KEY,
    CategoryName VARCHAR(50) NOT NULL,
    Description VARCHAR(250) DEFAULT NULL,
    BasePrice DECIMAL(10,2) NOT NULL DEFAULT 0.00
);

CREATE TABLE ROOM (
    RoomID VARCHAR(100) PRIMARY KEY,
    RoomNumber VARCHAR(100) NOT NULL,
    RoomPrice DECIMAL(10,2) NOT NULL DEFAULT 0.00,
    RoomStatus VARCHAR(20) NOT NULL DEFAULT 'Available',
    RoomFloor INT DEFAULT 1,
    RoomCapacity INT DEFAULT 1,
    CategoryID VARCHAR(100) NOT NULL,
    CONSTRAINT fk_room_category
        FOREIGN KEY (CategoryID) REFERENCES CATEGORY(CategoryID)
);

CREATE TABLE GUEST (
    GuestID VARCHAR(100) PRIMARY KEY,
    FullName VARCHAR(100) NOT NULL,
    IdentificationNumber VARCHAR(50) NOT NULL,
    TelNumber VARCHAR(20),
    Email VARCHAR(100),
    Address VARCHAR(250)
);

CREATE TABLE STAFF (
    StaffID VARCHAR(100) PRIMARY KEY,
    Password VARCHAR(100) NOT NULL
);

CREATE TABLE RESERVATION (
    ReservationID VARCHAR(100) PRIMARY KEY,
    CheckInDate VARCHAR(50) NOT NULL,
    CheckOutDate VARCHAR(50) NOT NULL,
    TotalNights INT NOT NULL DEFAULT 1,
    ReservationStatus VARCHAR(20) NOT NULL DEFAULT 'Pending',
    RoomID VARCHAR(100) NOT NULL,
    GuestID VARCHAR(100) NOT NULL,
    StaffID VARCHAR(100),
    CONSTRAINT fk_reservation_room
        FOREIGN KEY (RoomID) REFERENCES ROOM(RoomID),
    CONSTRAINT fk_reservation_guest
        FOREIGN KEY (GuestID) REFERENCES GUEST(GuestID),
    CONSTRAINT fk_reservation_staff
        FOREIGN KEY (StaffID) REFERENCES STAFF(StaffID)
);

CREATE TABLE PAYMENT (
    PaymentID VARCHAR(100) PRIMARY KEY,
    PaymentCost DECIMAL(10,2) NOT NULL DEFAULT 0.00,
    ExtraChargesDescription VARCHAR(100) DEFAULT NULL,
    ExtraChargesAmount DECIMAL(10,2) DEFAULT 0.00,
    TotalAmount DECIMAL(10,2) DEFAULT 0.00,
    PaymentDate VARCHAR(50) NOT NULL,
    PaymentMethod VARCHAR(5) NOT NULL DEFAULT 'Card',
    ReservationID VARCHAR(100) NOT NULL,
    StaffID VARCHAR(100),
    CONSTRAINT fk_payment_reservation
        FOREIGN KEY (ReservationID) REFERENCES RESERVATION(ReservationID),
    CONSTRAINT fk_payment_staff
        FOREIGN KEY (StaffID) REFERENCES STAFF(StaffID)
);

