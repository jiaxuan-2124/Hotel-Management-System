#include <cppconn/driver.h>
#include <cppconn/exception.h>
#include <cppconn/statement.h>
#include <iomanip> 
#include <mysql_connection.h>
#include <mysql_driver.h>
#include <sstream>
#include <memory>
#include <string>
#include <vector>
#include <algorithm>
#include <conio.h>
#include <fstream>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <chrono>
#include <iostream>

using namespace std;
using namespace sql;

void createUser(Connection* con);
void generateReport(Connection* con);
void roomOccupancyByMonth(Connection* con);
int getDaysInMonth(int month, int year);
void roomOccupancyByCategory(Connection* con);
void revenueByMonth(Connection* con);
void revenueByCategory(Connection* con);
void annualPerformanceSummary(Connection* con);

void staffMenu(Connection* con, string staffID);
void roomMenu(Connection* con);
void guestMenu(Connection* con);
void reservationMenu(Connection* con);
void paymentMenu(Connection* con, string staffID);

// room functions
void addRoomCategory(Connection* con);
string generateCategoryID(Connection* con);
void viewCategory(Connection* con);
void addRoom(Connection* con);
string generateRoomID(Connection* con);
void updateRoom(Connection* con);
void viewRoom(Connection* con);
void viewAllRooms(Connection* con);
void viewRoomByCategory(Connection* con);
void deleteRoom(Connection* con);
void searchRoom(Connection* con);

// guest functions
void addGuest(Connection* con);
string generateGuestID(Connection* con);
void viewGuest(Connection* con);
void updateGuest(Connection* con);
void searchGuest(Connection* con);
void deleteGuest(Connection* con);

// reservation functions
void addBooking(Connection* con);
bool checkRoomAvailability(Connection* con, string roomID, string checkIn, string checkOut);
string generateReservationID(Connection* con);
void modifyReservationStatus(Connection* con);
void viewBookingHistory(Connection* con);
void deleteBooking(Connection* con);
void searchBooking(Connection* con);

// payment functions
double generateBill(Connection* con, string resIDtoPay, string& extraDesc, double& extraAmount);
string setCurrentDate();
string generatePaymentID(Connection* con);
void paymentAndInvoice(Connection* con, string resIDtoPay, string staffID);
void printReceipt(Connection* con, string resIDtoPay);

string getMaskedPassword();

void createUser(Connection* con) {
    string staffID, password;
    system("cls");
    cout << "\n-----Register New Staff-----\n";
    cout << "Enter new StaffID (or X to cancel): ";
    cin >> staffID;

    if (staffID == "X" || staffID == "x") {
        cout << "Returning to menu...\n";
        cin.ignore();
        cin.get();
        system("cls");
        return;
    }

    cout << "Enter new staff password: ";
    password = getMaskedPassword();

    try {
        unique_ptr<PreparedStatement> pstmt(
            con->prepareStatement("INSERT INTO staff (staffID, password) VALUES (?, ?)")
        );
        pstmt->setString(1, staffID);
        pstmt->setString(2, password);
        pstmt->execute();

        cout << "\nStaff registered successfully!\n";
    }
    catch (sql::SQLException& e) {
        cout << "\nError: " << e.what() << endl;
    }
    cout << "Press Enter to return...";
    cin.ignore();
    cin.get();
    system("cls");
}

void generateReport(Connection* con) {
    while (true) {
        system("cls");
        int choice;
        cout << "\n-----REPORT GENERATION-----\n";
        cout << "1. Room Occupancy Report\n";
        cout << "2. Revenue Report\n";
        cout << "3. Annual Performance Summary\n";
        cout << "4. Return to Admin Menu\n";
        cout << "-------------------------\n";
        cout << "Enter your choice: ";
        cin >> choice;

        while (cin.fail()) {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "Invalid input. Enter a number between 1 and 4:";
            cin >> choice;
        }

        switch (choice) {
        case 1:
            system("cls");
            int roomChoice;
            cout << "\n----------ROOM OCCUPANCY REPORT----------";
            cout << "\n1. By Month";
            cout << "\n2. By Room Category";
            cout << "\n3. Return to Admin Menu";
            cout << "\nEnter your choice: ";
            cin >> roomChoice;

            if (roomChoice == 1) {
                roomOccupancyByMonth(con);
            }
            else if (roomChoice == 2) {
                roomOccupancyByCategory(con);
            }
            else if (roomChoice == 3) {
                cout << "\nReturning to admin menu...\n";
                system("pause");
                return;
            }
            else {
                cout << "Invalid choice. \nPlease enter a number between 1 and 3 only\n";
            }
            break;
        case 2:
            system("cls");
            int revChoice;
            cout << "\n----------REVENUE REPORT----------";
            cout << "\n1. By Month";
            cout << "\n2. By Room Category";
            cout << "\n3. Return to Admin Menu";
            cout << "\nEnter your choice: ";
            cin >> revChoice;

            if (revChoice == 1) {
                revenueByMonth(con);
            }
            else if (revChoice == 2) {
                revenueByCategory(con);
            }
            else if (revChoice == 3) {
                cout << "\nReturning to admin menu...\n";
                system("pause");
                return;
            }
            else {
                cout << "Invalid choice. \nPlease enter a number between 1 and 3 only\n";
            }
            break;
        case 3:
            system("cls");
            annualPerformanceSummary(con);
            break;
        case 4:
            cout << "Returning to admin memu.\n";
            system("pause");
            system("cls");
            return;
        default:
            cout << "Invalid choice. \nPlease enter a number between 1 and 4\n";
            system("pause");
            system("cls");
        }
    }
}

void roomOccupancyByMonth(Connection* con) {
    system("cls");

    string months[] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
    double previousOccupancyRate = -1;
    int previousMonth = -1;
    int bookings[12] = { 0 };
    int roomNights[12] = { 0 };
    double occupancy[12] = { 0.0 };

    int yearChoice;
    cout << "\nEnter year of choice(from 2024 to 2025): ";
    cin >> yearChoice;

    if (yearChoice < 2024 || yearChoice > 2025) {
        cout << "Invalid year selected.\n";
        return;
    }

    unique_ptr<PreparedStatement> pstmt;
    unique_ptr<ResultSet> res;

    pstmt.reset(con->prepareStatement(
        "SELECT "
        "MONTH(r.CheckInDate) AS Month, "
        "COUNT(r.RoomID) AS RoomBooked, "
        "SUM(r.TotalNights) AS RoomNightsBooked, "
        "(SELECT COUNT(RoomID) FROM ROOM) AS TotalRooms "
        "FROM reservation r "
        "WHERE YEAR(r.CheckInDate) = ? "
        "GROUP BY MONTH(r.CheckInDate)"
    ));

    pstmt->setInt(1, yearChoice);

    res.reset(pstmt->executeQuery());

    cout << "\n================================= ROOM OCCUPANCY REPORT =================================\n";
    cout << "Monthly Room Occupancy Distribution: " << endl;

    while (res->next()) {
        int month = res->getInt("Month"); // 1–12

        bookings[month - 1] = res->getInt("RoomBooked");
        roomNights[month - 1] = res->getInt("RoomNightsBooked");

        int days = getDaysInMonth(month, yearChoice);
        int totalRooms = res->getInt("TotalRooms");

        occupancy[month - 1] =
            (double)roomNights[month - 1] / (totalRooms * days) * 100;
    }

    for (int i = 0; i < 12; i++) {
        if (bookings[i] == 0) continue;

        cout << left << setw(10) << (months[i] + ":");

        string stars;
        for (int j = 0; j < bookings[i]; j++)
            stars += "*";

        cout << left << setw(25) << stars
            << "(" << bookings[i] << ")\n";
    }

    int highest = INT_MIN, lowest = INT_MAX;
    int highMonth = 0, lowMonth = 0;

    for (int i = 0; i < 12; i++) {
        if (bookings[i] == 0) continue;

        if (bookings[i] > highest) {
            highest = bookings[i];
            highMonth = i;
        }
        if (bookings[i] < lowest) {
            lowest = bookings[i];
            lowMonth = i;
        }
    }

    cout << "-------------------------------------------------------------------------------------------\n";
    cout << "Highest Booking Month : " << months[highMonth]
        << " (" << highest << " bookings)\n";
    cout << "Lowest Booking Month  : " << months[lowMonth]
        << " (" << lowest << " bookings)\n";

    int maxMonthLength = 0;
    for (int i = 0; i < 12; i++) {
        int len = months[i].length();
        if (len > maxMonthLength) maxMonthLength = len;
    }

    cout << "-------------------------------------------------------------------------------------------\n";
    cout << "Monthly Occupancy Rates:\n";

    for (int i = 0; i < 12; i++) {
        if (occupancy[i] == 0) continue;

        cout << left << setw(maxMonthLength + 2) << (months[i] + ":")
            << fixed << setprecision(2)
            << occupancy[i] << "%\n";
    }

    cout << "-------------------------------------------------------------------------------------------\n";
    cout << "Monthly Occupancy Rate Trend Analysis:\n";

    for (int i = 1; i < 12; i++) {
        if (occupancy[i] == 0 || occupancy[i - 1] == 0) continue;

        double change = ((occupancy[i] - occupancy[i - 1]) / occupancy[i - 1]) * 100;

        string arrowPart = months[i - 1] + " -> " + months[i] + ":";

        int arrowWidth = (maxMonthLength * 2) + 5; 

        cout << left << setw(arrowWidth) << arrowPart;

        if (change > 0)
            cout << "(+" << fixed << setprecision(2) << change << "% change from last month)\n";
        else
            cout << "(" << fixed << setprecision(2) << change << "% change from last month)\n";
    }
    system("pause");
}

int getDaysInMonth(int month, int year) {
    if (month == 2) { 
        if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0))
            return 29;
        else
            return 28;
    }

    int daysInMonth[12] = {
        31,28,31,30,31,30,31,31,30,31,30,31
    };

    return daysInMonth[month - 1];
}

void roomOccupancyByCategory(Connection* con) {
    system("cls");

    string categories[] = { "Standard", "Deluxe", "Superior", "Executive" };
    string categoryIDs[] = { "C01", "C02", "C03", "C04" };

    int bookings[4] = { 0 };
    int roomNights[4] = { 0 };
    double occupancy[4] = { 0.0 };

    int yearChoice;
    cout << "\nEnter year of choice (2024 to 2025): ";
    cin >> yearChoice;

    if (yearChoice < 2024 || yearChoice > 2025) {
        cout << "Invalid year selected.\n";
        return;
    }

    bool leapYear =
        (yearChoice % 4 == 0 && yearChoice % 100 != 0) || (yearChoice % 400 == 0);
    int daysInYear = leapYear ? 366 : 365;

    unique_ptr<PreparedStatement> pstmt;
    unique_ptr<ResultSet> res;

    pstmt.reset(con->prepareStatement(
        "SELECT "
        "rm.CategoryID, "
        "COUNT(r.RoomID) AS RoomBooked, "
        "SUM(r.TotalNights) AS RoomNightsBooked, "
        "(SELECT COUNT(*) FROM ROOM rm2 WHERE rm2.CategoryID = rm.CategoryID) AS TotalRooms "
        "FROM reservation r "
        "JOIN ROOM rm ON r.RoomID = rm.RoomID "
        "WHERE YEAR(r.CheckInDate) = ? "
        "GROUP BY rm.CategoryID "
        "ORDER BY rm.CategoryID"
    ));

    pstmt->setInt(1, yearChoice);
    res.reset(pstmt->executeQuery());

    while (res->next()) {
        string catID = res->getString("CategoryID");

        int index = -1;
        for (int i = 0; i < 4; i++) {
            if (catID == categoryIDs[i]) {
                index = i;
                break;
            }
        }

        if (index == -1) continue;

        bookings[index] = res->getInt("RoomBooked");
        roomNights[index] = res->getInt("RoomNightsBooked");

        int totalRooms = res->getInt("TotalRooms");

        occupancy[index] =
            (double)roomNights[index] / (totalRooms * daysInYear) * 100;
    }

    int maxCategoryLength = 0;
    for (int i = 0; i < 4; i++) {
        int len = categories[i].length();
        if (len > maxCategoryLength) maxCategoryLength = len;
    }

    int maxStars = 0;
    for (int i = 0; i < 4; i++) {
        if (bookings[i] > maxStars) maxStars = bookings[i];
    }

    const int TOTAL_WIDTH = maxCategoryLength + 2 + maxStars + 10;

    cout << "\n======================= ROOM OCCUPANCY BY CATEGORY =======================\n";
    cout << "Category Booking Distribution:\n";

    for (int i = 0; i < 4; i++) {
        cout << left << setw(maxCategoryLength + 4) << (categories[i] + " :");

        for (int j = 0; j < bookings[i]; j++)
            cout << "*";

        int currentLength = maxCategoryLength + 2 + bookings[i];
        int spacesNeeded = TOTAL_WIDTH - currentLength;

        for (int s = 0; s < spacesNeeded; s++)
            cout << " ";

        cout << "(" << bookings[i] << ")\n";
    }

    int highest = INT_MIN, lowest = INT_MAX;
    int highCat = 0, lowCat = 0;

    for (int i = 0; i < 4; i++) {
        if (bookings[i] > highest) {
            highest = bookings[i];
            highCat = i;
        }
        if (bookings[i] < lowest) {
            lowest = bookings[i];
            lowCat = i;
        }
    }

    cout << "--------------------------------------------------------------------------\n";
    cout << "Highest Booking Category : " << categories[highCat]
        << " (" << highest << " bookings)\n";
    cout << "Lowest Booking Category  : " << categories[lowCat]
        << " (" << lowest << " bookings)\n";

    cout << "--------------------------------------------------------------------------\n";
    cout << "Category Occupancy Rates:\n";

    for (int i = 0; i < 4; i++) {
        cout << left << setw(maxCategoryLength + 2) << (categories[i] + ":")
            << fixed << setprecision(2)
            << occupancy[i] << "%\n";
    }

    int totalRoomNights = 0;
    for (int i = 0; i < 4; i++) {
        totalRoomNights += roomNights[i];
    }

    double contribution[4] = { 0.0 };

    for (int i = 0; i < 4; i++) {
        if (totalRoomNights > 0)
            contribution[i] =
            (double)roomNights[i] / totalRoomNights * 100;
    }

    cout << "--------------------------------------------------------------------------\n";
    cout << "Room Occupancy Contribution by Category:\n";

    for (int i = 0; i < 4; i++) {
        cout << left << setw(maxCategoryLength + 3) << (categories[i] + ":")
            << fixed << setprecision(2)
            << contribution[i] << "% of total occupied room nights\n";
    }

    system("pause");
}

void revenueByMonth(Connection* con) {
    system("cls");

    string months[] = {
        "January", "February", "March", "April", "May", "June",
        "July", "August", "September", "October", "November", "December"
    };

    double revenue[12] = { 0.0 };
    const int SCALE = 1000;

    int yearChoice;
    cout << "\nEnter year of choice (2024 to 2025): ";
    cin >> yearChoice;

    if (yearChoice < 2024 || yearChoice > 2025) {
        cout << "Invalid year selected.\n";
        system("pause");
        return;
    }

    unique_ptr<PreparedStatement> pstmt;
    unique_ptr<ResultSet> res;

    pstmt.reset(con->prepareStatement(
        "SELECT "
        "MONTH(res.CheckOutDate) AS Month, "
        "SUM(p.TotalAmount) AS TotalRevenue "
        "FROM payment p "
        "JOIN reservation res ON p.ReservationID = res.ReservationID "
        "WHERE YEAR(res.CheckOutDate) = ? "
        "GROUP BY MONTH(res.CheckOutDate) "
        "ORDER BY MONTH(res.CheckOutDate)"
    ));

    pstmt->setInt(1, yearChoice);
    res.reset(pstmt->executeQuery());

    // Store revenue per month
    while (res->next()) {
        int month = res->getInt("Month");   // 1–12
        revenue[month - 1] = res->getDouble("TotalRevenue");
    }

    int maxStars = 0;
    for (int i = 0; i < 12; i++) {
        if (revenue[i] == 0) continue;
        int stars = static_cast<int>(revenue[i] / SCALE);
        if (stars > maxStars) maxStars = stars;
    }

    const int TOTAL_WIDTH = 50;

    cout << "\n========================== MONTHLY REVENUE REPORT ==========================\n";
    cout << "Monthly Revenue Distribution:\n";
    cout << "----------------------------------------------------------------------------\n";
    cout << "Each '*' represents RM " << SCALE << endl;

    for (int i = 0; i < 12; i++) {
        if (revenue[i] == 0) continue;

        cout << setw(12) << left << months[i] << " | ";

        int stars = static_cast<int>(revenue[i] / SCALE);
        for (int j = 0; j < stars; j++)
            cout << "*";

        int currentLength = 12 + 3 + stars; 
        int spacesNeeded = TOTAL_WIDTH - currentLength;

        for (int s = 0; s < spacesNeeded; s++)
            cout << " ";

        cout << "(RM " << fixed << setprecision(2) << revenue[i] << ")\n";
    }

    double highest = -1;
    double lowest = DBL_MAX;
    int highMonth = -1;
    int lowMonth = -1;

    for (int i = 0; i < 12; i++) {
        if (revenue[i] == 0) continue;

        if (revenue[i] > highest) {
            highest = revenue[i];
            highMonth = i;
        }
        if (revenue[i] < lowest) {
            lowest = revenue[i];
            lowMonth = i;
        }
    }

    cout << "----------------------------------------------------------------------------\n";
    if (highMonth != -1) {
        cout << "Highest Revenue Month : "
            << months[highMonth]
            << " (RM " << fixed << setprecision(2)
            << highest << ")\n";

        cout << "Lowest Revenue Month  : "
            << months[lowMonth]
            << " (RM " << fixed << setprecision(2)
            << lowest << ")\n";
    }
    else {
        cout << "No revenue data available for this year.\n";
    }

    cout << "----------------------------------------------------------------------------\n";
    cout << "Monthly Revenue Trend Analysis:\n";

    for (int i = 1; i < 12; i++) {
        if (revenue[i] == 0 || revenue[i - 1] == 0) continue;

        double change = ((revenue[i] - revenue[i - 1]) / revenue[i - 1]) * 100;

        string arrowStr = months[i - 1] + " -> " + months[i] + ":";

        cout << left << setw(25) << arrowStr;

        if (change > 0)
            cout << "(+" << fixed << setprecision(2) << change << "% change from last month)\n";
        else
            cout << "(" << fixed << setprecision(2) << change << "% change from last month)\n";
    }

    system("pause");
}



void revenueByCategory(Connection* con) {
    system("cls");

    string categories[10];
    double revenue[10] = { 0.0 };
    int count = 0;

    int yearChoice;
    cout << "\nEnter year of choice (2024 to 2025): ";
    cin >> yearChoice;

    if (yearChoice < 2024 || yearChoice > 2025) {
        cout << "Invalid year selected.\n";
        system("pause");
        return;
    }

    unique_ptr<PreparedStatement> pstmt;
    unique_ptr<ResultSet> res;

    pstmt.reset(con->prepareStatement(
        "SELECT "
        "c.CategoryName, "
        "SUM(p.TotalAmount) AS TotalRevenue "
        "FROM payment p "
        "JOIN reservation res ON p.ReservationID = res.ReservationID "
        "JOIN room r ON res.RoomID = r.RoomID "
        "JOIN category c ON r.CategoryID = c.CategoryID "
        "WHERE YEAR(res.CheckOutDate) = ? "
        "GROUP BY c.CategoryName "
        "ORDER BY TotalRevenue DESC"
    ));

    pstmt->setInt(1, yearChoice);
    res.reset(pstmt->executeQuery());

    while (res->next() && count < 10) {
        categories[count] = res->getString("CategoryName");
        revenue[count] = res->getDouble("TotalRevenue");
        count++;
    }

    if (count == 0) {
        cout << "\nNo revenue data available.\n";
        system("pause");
        return;
    }

    const int SCALE = 1000;

    int maxStars = 0;
    for (int i = 0; i < count; i++) {
        int stars = static_cast<int>(revenue[i] / SCALE);
        if (stars > maxStars) maxStars = stars;
    }

    cout << "\n======================= REVENUE BY ROOM CATEGORY =======================\n";
    cout << "Revenue Distribution by Room Categories:\n";
    cout << "------------------------------------------------------------------------\n";
    cout << "Each '*' represents RM " << SCALE << endl;

    for (int i = 0; i < count; i++) {
        cout << setw(12) << left << categories[i] << " | ";

        int stars = static_cast<int>(revenue[i] / SCALE);
        for (int j = 0; j < stars; j++)
            cout << "*";

        for (int s = stars; s < maxStars + 5; s++)
            cout << " ";

        cout << "(RM " << fixed << setprecision(2) << revenue[i] << ")\n";
    }

    cout << "------------------------------------------------------------------------\n";
    cout << "Highest Revenue Category : "
        << categories[0] << " (RM "
        << fixed << setprecision(2) << revenue[0] << ")\n";

    cout << "Lowest Revenue Category  : "
        << categories[count - 1] << " (RM "
        << fixed << setprecision(2) << revenue[count - 1] << ")\n";

    double totalRevenue = 0;
    for (int i = 0; i < count; i++) {
        totalRevenue += revenue[i];
    }
    cout << "------------------------------------------------------------------------\n";
    cout << "Revenue Contribution by Category:\n";

    for (int i = 0; i < count; i++) {
        double percent = (revenue[i] / totalRevenue) * 100;

        cout << setw(12) << left << categories[i] << ": "
            << fixed << setprecision(2)
            << percent << "% of total revenue\n";
    }

    system("pause");
}


void annualPerformanceSummary(Connection* con) {
    system("cls");
    int yearChoice;
    cout << "\nEnter year of choice(from 2024 to 2025): ";
    cin >> yearChoice;

    if (yearChoice < 2024 || yearChoice > 2025) {
        cout << "Invalid year selected.\n";
        return;
    }

    unique_ptr<PreparedStatement> pstmt;
    unique_ptr<ResultSet> res;

    pstmt.reset(con->prepareStatement(
        "WITH YearData AS ( "
        "SELECT ? AS ReportYear, "

        /* 1. Annual Volume Metrics */
        "(SELECT COUNT(*) FROM category) AS TotalCategories, "
        "(SELECT COUNT(*) FROM room) AS TotalRooms, "

        "COUNT(DISTINCT res.ReservationID) AS AnnualReservations, "
        "COUNT(DISTINCT res.GuestID) AS TotalGuestsServed, "

        /* Repeat Guests */
        "( "
        "   SELECT COUNT(*) "
        "   FROM ( "
        "       SELECT GuestID "
        "       FROM reservation "
        "       WHERE YEAR(CheckInDate) = ? "
        "       GROUP BY GuestID "
        "       HAVING COUNT(*) > 1 "
        "   ) AS RepeatGuestList "
        ") AS RepeatGuests, "

        /* 2. Revenue Analysis */
        "MIN(r.RoomPrice) AS LowestRoomRate, "
        "MAX(r.RoomPrice) AS HighestRoomRate, "
        "AVG(r.RoomPrice) AS AverageRoomRate, "
        "SUM(res.TotalNights) AS TotalRoomNightsSold, "
        "SUM(p.TotalAmount) AS EstimatedAnnualRevenue, "

        /* 3. Booking Efficiency */
        "(SUM(res.TotalNights) * 100.0) / "
        "((SELECT COUNT(*) FROM room) * 365) AS AverageOccupancyRate, "

        /* Booking Growth vs Last Year */
        "( "
        "   ( "
        "       COUNT(DISTINCT res.ReservationID) - "
        "       ( "
        "           SELECT COUNT(*) "
        "           FROM reservation "
        "           WHERE YEAR(CheckInDate) = ? - 1 "
        "       ) "
        "   ) * 100.0 / "
        "   NULLIF( "
        "       ( "
        "           SELECT COUNT(*) "
        "           FROM reservation "
        "           WHERE YEAR(CheckInDate) = ? - 1 "
        "       ), 0 "
        "   ) "
        ") AS AnnualBookingGrowth "

        "FROM reservation res "
        "JOIN room r ON res.RoomID = r.RoomID "
        "LEFT JOIN payment p ON res.ReservationID = p.ReservationID "
        "WHERE YEAR(res.CheckInDate) = ? "
        ") "
        "SELECT * FROM YearData;"
    ));



    pstmt->setInt(1, yearChoice); // SELECT ? AS ReportYear
    pstmt->setInt(2, yearChoice); // Repeat guests subquery
    pstmt->setInt(3, yearChoice); // Booking growth (year - 1)
    pstmt->setInt(4, yearChoice); // Booking growth (year - 1)
    pstmt->setInt(5, yearChoice); // Main WHERE clause

    res.reset(pstmt->executeQuery());

    if (res->next()) {
        cout << "\nYEARLY PERFORMANCE SNAPSHOT (" << yearChoice << ")\n";

        cout << "\n1. ANNUAL VOLUME METRICS:\n";
        cout << "Total Categories Available: " << res->getInt("TotalCategories") <<" categories"<< endl;
        cout << "Total Hotel Rooms: " << res->getInt("TotalRooms") << " rooms" << endl;
        cout << "Annual Reservations: " << res->getInt("AnnualReservations") << " reservations" << endl;
        cout << "Total Guests Served: " << res->getInt("TotalGuestsServed") << " guests" << endl;
        cout << "Repeat Guests: " << res->getInt("RepeatGuests") << " guests" << endl;

        cout << "\n2. ANNUAL REVENUE ANALYSIS:\n";
        cout << "Lowest Room Rate Offered: RM " << res->getDouble("LowestRoomRate") << endl;
        cout << "Highest Room Rate Charged: RM " << res->getDouble("HighestRoomRate") << endl;
        cout << "Average Room Rate: RM " << res->getDouble("AverageRoomRate") << endl;
        cout << "Total Room Nights Sold: " << res->getInt("TotalRoomNightsSold") << " nights" << endl;
        cout << "Estimated Annual Room Revenue: RM "
            << res->getDouble("EstimatedAnnualRevenue") << endl;

        cout << "\n4. BOOKING EFFICIENCY:\n";
        cout << "Average Occupancy Rate: "
            << res->getDouble("AverageOccupancyRate") << "%\n";
        if (yearChoice == 2025) {
            cout << "Annual Booking Growth: "
                << res->getDouble("AnnualBookingGrowth") << "% compared to previous year\n";
        }
    }
    system("pause");

}

bool staffLogin(Connection* con, string& outStaffID) {
    system("cls");
    cout << "\n-----Staff Login-----\n";
    cout << "Enter your staff id (or X to return): ";
    string staffID;
    cin >> staffID;

    if (staffID == "X" || staffID == "x") {
        cout << "Returning to Main Menu...\n";
        cout << "Press Enter to continue...";
        cin.ignore();
        cin.get();
        system("cls");
        return false;
    }

    cout << "Password: ";
    string password = getMaskedPassword();

    unique_ptr<PreparedStatement> pstmt(
        con->prepareStatement("SELECT * FROM staff WHERE staffID = ? AND password = ?")
    );
    pstmt->setString(1, staffID);
    pstmt->setString(2, password);
    unique_ptr<ResultSet> res(pstmt->executeQuery());
    
    if (res->next()) {
        outStaffID = staffID;
        system("cls");
        cout << "Login successful. Welcome, Staff " << staffID << endl;
        return true;
    }
    else {
        cout << "Invalid staff id or password.\n";
        cout << "Returning to Main Menu...\n";
        cout << "Press Enter to continue...";
        cin.ignore();
        cin.get();
        system("cls");
        return false;
    }
}

void staffMenu(Connection* con, string staffID) {
    while (true) {
        int choice;
        cout << "\n-------STAFF MENU-------\n";
        cout << "1. Room Management\n";
        cout << "2. Guest Management\n";
        cout << "3. Room Reservation\n";
        cout << "4. Payment and Billing\n";
        cout << "5. Return to Main Menu\n";
        cout << "--------------------------\n";
        cout << "Enter your choice: ";
        cin >> choice;

        while (cin.fail()) {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "Invalid input. \nEnter a number between 1 and 5:";
            cin >> choice;
        }

        switch (choice) {
        case 1:
            system("cls");
            roomMenu(con);
            break;
        case 2:
            system("cls");
            guestMenu(con);
            break;
        case 3:
            system("cls");
            reservationMenu(con);
            break;
        case 4:
            system("cls");
            paymentMenu(con, staffID);
            break;
        case 5:
            cout << "Logging out...\nReturning to main menu.\n";
            system("pause");
            system("cls");
            return;
        default:
            cout << "Invalid choice. \nPlease enter a number between 1 and 5\n";
            system("pause");
            system("cls");
        }
    }
}

void roomMenu(Connection* con) {
    while (true) {
        system("cls");
        int choice;
        cout << "\n----------- ROOM MENU ----------\n";
        cout << "1. Add Room Category\n";
        cout << "2. Add Room\n";
        cout << "3. View Rooms\n";
        cout << "4. Update Room Information\n";
        cout << "5. Delete Room\n";
        cout << "6. Search Room\n";
        cout << "7. Return to Staff Menu\n";
        cout << "--------------------------------\n";
        cout << "Enter your choice: ";
        cin >> choice;

        while (cin.fail()) {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "Invalid input. \nEnter a number between 1 and 7:";
            cin >> choice;
        }

        switch (choice) {
        case 1:
            system("cls");
            addRoomCategory(con);
            break;
        case 2:
            system("cls");
            addRoom(con);
            break;
        case 3:
            system("cls");
            viewRoom(con);
            break;
        case 4:
            system("cls");
            updateRoom(con);
            break;
        case 5:
            system("cls");
            deleteRoom(con);
            break;
        case 6:
            system("cls");
            searchRoom(con);
            break;
        case 7:
            cout << "Returning to staff memu.\n";
            system("pause");
            system("cls");
            return;
        default:
            cout << "Invalid choice. \nPlease enter a number between 1 and 7\n";
            system("pause");
            system("cls");
        }
    }
}

void addRoomCategory(Connection* con) {
    while (true) {
        system("cls");

        viewCategory(con);

        string categoryID, name, description;

        cout << "\n----------ADD ROOM CATEGORY----------\n";
        cout << "Category ID: ";
        categoryID = generateCategoryID(con);
        cout << categoryID << endl;

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        cout << "\nEnter Category Name (or X to return): ";
        getline(cin, name);

        if (name == "X" || name == "x") {
            cout << "\nReturning to Room Menu...\n";
            cout << "Press Enter to continue...";
            cin.ignore();
            cin.get();
            system("cls");
            return;
        }

        cout << "\nEnter Category Description: ";
        getline(cin, description);

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        try {
            unique_ptr<PreparedStatement> pstmt(
                con->prepareStatement(
                    "INSERT INTO category (CategoryID, CategoryName, `Description`) "
                    "VALUES (?, ?, ?)"
                )
            );

            pstmt->setString(1, categoryID);
            pstmt->setString(2, name);
            pstmt->setString(3, description);

            pstmt->execute();  

            cout << "\nCategory inserted successfully.\n";
        }
        catch (SQLException& e) {
            cout << "\nError inserting category: " << e.what() << endl;
        }

        cout << "\nDo you want to add another category (Y/N)? ";
        char option;
        cin >> option;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        if (option != 'Y' && option != 'y') {
            break;
        }
    }
}

string generateCategoryID(Connection* con) {
    unique_ptr<PreparedStatement> pstmt;
    unique_ptr<ResultSet> res;

    pstmt.reset(con->prepareStatement(
        "SELECT CategoryID FROM category ORDER BY CategoryID DESC LIMIT 1"
    ));

    res.reset(pstmt->executeQuery());

    if (res->next()) {
        string lastID = res->getString("CategoryID");
        int number = stoi(lastID.substr(1));
        number++;

        stringstream ss;
        ss << "C" << setw(2) << setfill('0') << number;
        return ss.str();
    }

    // If no payment record exists yet
    return "C01";
}

void viewCategory(Connection* con) {
    unique_ptr<PreparedStatement> pstmtCat;
    unique_ptr<ResultSet> resCat;

    pstmtCat.reset(
        con->prepareStatement(
            "SELECT CategoryID, CategoryName FROM category"
        )
    );

    resCat.reset(pstmtCat->executeQuery());

    cout << "\n=============== ROOM CATEGORIES ==============\n";
    cout << left
        << setw(15) << "| Category ID"
        << setw(30) << "| Category Name"
        << "|\n";
    cout << "----------------------------------------------\n";

    while (resCat->next()) {
        cout << left
            << setw(15) << ("| " + resCat->getString("CategoryID"))
            << setw(30) << ("| " + resCat->getString("CategoryName"))
            << "|\n";
    }

    cout << "==============================================\n";
}

void addRoom(Connection* con) {
    while (true) {
        system("cls");
        viewCategory(con);

        // ===== Display Current Rooms =====
        cout << "\nCurrent Room List:\n";
        viewAllRooms(con);

        // ===== Input Variables =====
        string id, status, categoryID;
        int roomNumber, floor, capacity;
        double price;

        cout << "\n---------- ADD ROOM ----------\n";

        // ===== Room ID =====
        cout << "Room ID: ";
        id = generateRoomID(con);
        cout << id << endl;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        // ===== Room Number =====
        cout << "\nEnter Room Number (or enter 0 to return): ";
        while (!(cin >> roomNumber)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input. Enter a valid room number: ";
        }
        if (roomNumber == 0) {
            cout << "\nReturning to Room Menu...";
            cout << "\nPress Enter to continue...";
            cin.ignore();
            cin.get();
            system("cls");
            return;
        }

        // ===== Room Price =====
        cout << "\nEnter Room Price: ";
        while (!(cin >> price)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input. Enter a valid price: ";
        }

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        // ===== Room Status =====
        cout << "\nEnter Room Status (Available | Occupied): ";
        getline(cin, status);

        // ===== Room Floor =====
        cout << "\nEnter Room Floor (1 - 4): ";
        while (!(cin >> floor) || floor < 1 || floor > 4) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input. Enter floor between 1 and 4: ";
        }

        // ===== Room Capacity =====
        cout << "\nEnter Room Capacity (1 - 4): ";
        while (!(cin >> capacity) || capacity < 1 || capacity > 4) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input. Enter capacity between 1 and 4: ";
        }

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        // ===== Category ID =====
        cout << "\nEnter Category ID: ";
        getline(cin, categoryID);

        // ===== Insert Room =====
        try {
            unique_ptr<PreparedStatement> pstmt(
                con->prepareStatement(
                    "INSERT INTO room "
                    "(RoomID, RoomNumber, RoomPrice, RoomStatus, RoomFloor, RoomCapacity, CategoryID) "
                    "VALUES (?, ?, ?, ?, ?, ?, ?)"
                )
            );

            pstmt->setString(1, id);
            pstmt->setInt(2, roomNumber);
            pstmt->setDouble(3, price);
            pstmt->setString(4, status);
            pstmt->setInt(5, floor);
            pstmt->setInt(6, capacity);
            pstmt->setString(7, categoryID);

            pstmt->execute();

            cout << "\n\033[1;32mRoom added successfully.\033[0m\n";
        }
        catch (SQLException& e) {
            cout << "\n\033[1;31mSQL Error: " << e.what() << "\033[0m\n";
        }

        // ===== Repeat Option =====
        char option;
        cout << "\nAdd another room? (Y/N): ";
        cin >> option;

        if (option != 'Y' && option != 'y') {
            break;
        }
    }
}

string generateRoomID(Connection* con) {
    unique_ptr<PreparedStatement> pstmt;
    unique_ptr<ResultSet> res;

    pstmt.reset(con->prepareStatement(
        "SELECT RoomID FROM room ORDER BY RoomID DESC LIMIT 1"
    ));

    res.reset(pstmt->executeQuery());

    if (res->next()) {
        string lastID = res->getString("RoomID");
        int number = stoi(lastID.substr(1));
        number++;

        stringstream ss;
        ss << "R" << setw(3) << setfill('0') << number;
        return ss.str();
    }

    // If no payment record exists yet
    return "R001";
}

void viewRoom(Connection* con) {
    while (true) {
        system("cls");
        int option;
        cout << "\n-------View Rooms-------\n";
        cout << "1. View Room Categories\n";
        cout << "2. View All Rooms\n";
        cout << "3. View Rooms by Category\n";
        cout << "4. Return to Room Menu\n";
        cout << "Choose an option: ";
        cin >> option;
        cin.ignore();

        if (option == 1) {
            viewCategory(con);
            system("pause");
        }
        else if (option == 2) {
            viewAllRooms(con);   
            system("pause");
        }
        else if (option == 3) {
            viewRoomByCategory(con);  
            system("pause");
        }
        else if (option == 4) {
            cout << "\nReturning to Room Menu...\n";
            cout << "Press Enter to continue...";
            cin.get(); 
            system("cls");
            return;   
        }
        else {
            cout << "Invalid option. Press Enter to try again...\n";
            cin.get(); 
            system("cls");
        }
    }
}

void viewAllRooms(Connection* con) {
    unique_ptr<PreparedStatement> pstmt;
    unique_ptr<ResultSet> res;

    pstmt.reset(con->prepareStatement(
        "SELECT RoomID, RoomNumber, RoomPrice, RoomStatus, RoomFloor, RoomCapacity, CategoryID FROM room"
    ));

    res.reset(pstmt->executeQuery());

    cout << "\n==================================================== ROOM LIST =====================================================\n";
    cout << left
        << setw(12) << "| Room ID"
        << setw(16) << "| Room Number"
        << setw(18) << "| Room Price(RM)"
        << setw(18) << "| Room Status"
        << setw(15) << "| Room Floor"
        << setw(18) << "| Room Capacity"
        << setw(18) << "| Room Category"
        << "|\n";
    cout << "--------------------------------------------------------------------------------------------------------------------\n";

    while (res->next()) {
        cout << left
            << setw(12) << ("| " + res->getString("RoomID"))
            << setw(16) << ("| " + to_string(res->getInt("RoomNumber")))
            << setw(18) << ("| " + to_string((int)res->getDouble("RoomPrice")))
            << setw(18) << ("| " + res->getString("RoomStatus"))
            << setw(15) << ("| " + to_string(res->getInt("RoomFloor")))
            << setw(18) << ("| " + to_string(res->getInt("RoomCapacity")))
            << setw(18) << ("| " + res->getString("CategoryID"))
            << "|\n";
    }

    cout << "====================================================================================================================\n";
}

void viewRoomByCategory(Connection* con) {
    unique_ptr<PreparedStatement> pstmtCat;
    unique_ptr<ResultSet> resCat;

    pstmtCat.reset(con->prepareStatement(
        "SELECT CategoryID, CategoryName FROM category"
    ));
    resCat.reset(pstmtCat->executeQuery());

    cout << "\n---------------ROOM CATEGORIES----------------\n";
    cout << left
        << setw(15) << "| Category ID"
        << setw(30) << "| Category Name"
        << "|\n";
    cout << "----------------------------------------------\n";

    while (resCat->next()) {
        cout << left
            << setw(15) << ("| " + resCat->getString("CategoryID"))
            << setw(30) << ("| " + resCat->getString("CategoryName"))
            << "|\n";
    }
    cout << "----------------------------------------------\n";

    string categoryID;
    cout << "\nEnter Category ID to view rooms: ";
    getline(cin, categoryID);

    unique_ptr<PreparedStatement> pstmt;
    unique_ptr<ResultSet> res;

    pstmt.reset(con->prepareStatement(
        "SELECT RoomID, RoomNumber, RoomPrice, RoomStatus, RoomFloor, RoomCapacity "
        "FROM room WHERE CategoryID = ?"
    ));

    pstmt->setString(1, categoryID);
    res.reset(pstmt->executeQuery());

    system("cls");
    cout << "================================ ROOMS IN CATEGORY: " << categoryID << " =================================\n";
    cout << left
        << setw(10) << "| Room ID"
        << setw(14) << "| Room Number"
        << setw(18) << "| Room Price(RM)"
        << setw(16) << "| Room Status"
        << setw(14) << "| Room Floor"
        << setw(16) << "| Room Capacity"
        << "|\n";

    cout << "-----------------------------------------------------------------------------------------\n";
    while (res->next()) {
        string roomID = "| " + res->getString("RoomID");
        string roomNumber = "| " + to_string(res->getInt("RoomNumber"));
        string roomPrice = "| " + to_string((int)res->getDouble("RoomPrice"));
        string roomStatus = "| " + res->getString("RoomStatus");
        string roomFloor = "| " + to_string(res->getInt("RoomFloor"));
        string roomCapacity = "| " + to_string(res->getInt("RoomCapacity"));

        cout << left
            << setw(10) << roomID
            << setw(14) << roomNumber
            << setw(18) << roomPrice
            << setw(16) << roomStatus
            << setw(14) << roomFloor
            << setw(16) << roomCapacity
            << "|\n";
    }
    cout << "=========================================================================================\n";
    system("pause");
}

void updateRoom(Connection* con) {
    while (true) {
        system("cls");
        cout << "Current Room List:\n";
        viewAllRooms(con);

        cout << "\n===== Edit Room Details =====\n";
        cout << "Enter the Room ID of the room to update (or X to return): ";

        string roomID;
        cin >> roomID;

        if (roomID == "X" || roomID == "x") {
            cout << "\nReturning to Room Menu...\n";
            cout << "Press Enter to continue...";
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cin.get();
            system("cls");
            return;
        }

        // Check if room exists
        unique_ptr<PreparedStatement> checkStmt(
            con->prepareStatement(
                "SELECT RoomID, RoomNumber, RoomPrice, RoomStatus, RoomFloor, RoomCapacity, CategoryID "
                "FROM room WHERE RoomID = ?"
            )
        );
        checkStmt->setString(1, roomID);

        unique_ptr<ResultSet> res(checkStmt->executeQuery());

        if (!res->next()) {
            cout << "\033[1;31mNo room found with Room ID: " << roomID << "\033[0m\n";
            cout << "Press Enter to return...";
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cin.get();
            continue;   // allow user to try another room
        }

        int choice;
        cout << "\n======== Editing Room " << roomID << " ========\n";
        cout << "1. Room Number\n";
        cout << "2. Room Price\n";
        cout << "3. Room Status\n";
        cout << "4. Room Floor\n";
        cout << "5. Room Capacity\n";
        cout << "6. Room Category\n";
        cout << "Choose an option: ";
        cin >> choice;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        switch (choice) {

        case 1: {
            cout << "Enter new Room Number: ";
            int newValue;
            cin >> newValue;

            auto stmt = con->prepareStatement(
                "UPDATE room SET RoomNumber = ? WHERE RoomID = ?"
            );
            stmt->setInt(1, newValue);
            stmt->setString(2, roomID);
            stmt->executeUpdate();
            cout << "\033[1;32mRoom Number updated successfully!\033[0m\n";
            break;
        }

        case 2: {
            cout << "Enter new Room Price: RM ";
            double newValue;
            cin >> newValue;

            auto stmt = con->prepareStatement(
                "UPDATE room SET RoomPrice = ? WHERE RoomID = ?"
            );
            stmt->setDouble(1, newValue);
            stmt->setString(2, roomID);
            stmt->executeUpdate();
            cout << "\033[1;32mRoom Price updated successfully!\033[0m\n";
            break;
        }

        case 3: {
            cout << "Enter new Room Status: ";
            string newValue;
            getline(cin, newValue);

            auto stmt = con->prepareStatement(
                "UPDATE room SET RoomStatus = ? WHERE RoomID = ?"
            );
            stmt->setString(1, newValue);
            stmt->setString(2, roomID);
            stmt->executeUpdate();
            cout << "\033[1;32mRoom Status updated successfully!\033[0m\n";
            break;
        }

        case 4: {
            cout << "Enter new Room Floor: ";
            int newValue;
            cin >> newValue;

            auto stmt = con->prepareStatement(
                "UPDATE room SET RoomFloor = ? WHERE RoomID = ?"
            );
            stmt->setInt(1, newValue);
            stmt->setString(2, roomID);
            stmt->executeUpdate();
            cout << "\033[1;32mRoom Floor updated successfully!\033[0m\n";
            break;
        }

        case 5: {
            cout << "Enter new Room Capacity: ";
            int newValue;
            cin >> newValue;

            auto stmt = con->prepareStatement(
                "UPDATE room SET RoomCapacity = ? WHERE RoomID = ?"
            );
            stmt->setInt(1, newValue);
            stmt->setString(2, roomID);
            stmt->executeUpdate();
            cout << "\033[1;32mRoom Capacity updated successfully!\033[0m\n";
            break;
        }

        case 6: {
            cout << "Enter new Category ID: ";
            string newValue;
            getline(cin, newValue);

            auto stmt = con->prepareStatement(
                "UPDATE room SET CategoryID = ? WHERE RoomID = ?"
            );
            stmt->setString(1, newValue);
            stmt->setString(2, roomID);
            stmt->executeUpdate();
            cout << "\033[1;32mRoom Category updated successfully!\033[0m\n";
            break;
        }

        default:
            cout << "\033[1;31mInvalid option!\033[0m\n";
        }

        cout << "\nDo you want to update another room (Y/N)? ";
        char option;
        cin >> option;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        if (option != 'Y' && option != 'y') {
            break;
        }
    }
}

void deleteRoom(Connection* con) {
    while (true) {
        system("cls");
        viewAllRooms(con);

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        string idToDelete;
        cout << "\nEnter the Room ID of the room to delete (or X to return): ";
        cin >> idToDelete;

        if (idToDelete == "X" || idToDelete == "x") {
            cout << "Returning to Room Menu...\nPress Enter to continue...";
            cin.ignore();
            cin.get();
            system("cls");
            return;
        }

        // === Check if Room is Available or Occupied ===
        unique_ptr<PreparedStatement> ReStatus(
            con->prepareStatement(
                "SELECT RoomStatus "
                "FROM room "
                "WHERE RoomID = ?"
            )
        );
        ReStatus->setString(1, idToDelete);

        unique_ptr<ResultSet> ResStatus(ReStatus->executeQuery());

        if (ResStatus->next()) {
            string status = ResStatus->getString("RoomStatus");

            if (status == "Occupied") {
                cout << "\n\033[1;31mError: Room cannot be deleted because it is currently occupied.\033[0m\n";
                cout << "Press Enter to continue...";
                cin.ignore();
                cin.get();
                continue;
            }
        }

        unique_ptr<PreparedStatement> pstmt(
            con->prepareStatement("DELETE FROM room WHERE RoomID = ?")
        );
        pstmt->setString(1, idToDelete);

        int affected = pstmt->executeUpdate();

        if (affected > 0) {
            cout << "\033[1;32mRoom deleted successfully!\033[0m\n";
        }
        else {
            cout << "\033[1;31mFailed to delete room. Room ID not found.\033[0m\n";
        }

        // === Delete Again or Return ===
        int opt;
        cout << "\n1. Delete another room\n2. Return to Room Menu\nChoose: ";
        cin >> opt;

        if (opt != 1) {
            system("cls");
            break;
        }
    }
}

//Search by room status and room capacity
//This is to make it easier for hotel staff to look for room to book for guest
void searchRoom(Connection* con) {
    unique_ptr<PreparedStatement> pstmt;
    unique_ptr<ResultSet> res;

    string roomStatus;
    int minCapacity;
    char roomStats;

    cout << "\n--------------- SEARCH ROOM ----------------\n";

    // ===== LOOP until valid room status =====
    while (true) {
        cout << "Enter Room Status (A: Available / O: Occupied): ";
        cin >> roomStats;

        roomStats = toupper(roomStats);

        if (roomStats == 'A') {
            roomStatus = "Available";
            break;
        }
        else if (roomStats == 'O') {
            roomStatus = "Occupied";
            break;
        }
        else {
            cout << "Invalid input. Please enter A or O only.\n\n";
        }
    }

    // ===== Input minimum capacity =====
    cout << "\nEnter Minimum Room Capacity: ";
    while (!(cin >> minCapacity)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Enter a number: ";
    }

    // ===== SQL Query =====
    pstmt.reset(con->prepareStatement(
        "SELECT RoomID, RoomNumber, RoomPrice, RoomFloor, CategoryID "
        "FROM room "
        "WHERE RoomStatus = ? AND RoomCapacity >= ?"
    ));

    pstmt->setString(1, roomStatus);
    pstmt->setInt(2, minCapacity);

    res.reset(pstmt->executeQuery());

    cout << "\n=============================== ROOM LIST ===============================\n";

    cout << left
        << setw(12) << "| Room ID"
        << setw(15) << "| Room Number"
        << setw(18) << "| Room Price(RM)"
        << setw(15) << "| Room Floor"
        << setw(12) << "| Category"
        << "|\n";

    cout << "-------------------------------------------------------------------------\n";

    bool found = false;
    while (res->next()) {
        found = true;
        cout << left
            << setw(12) << ("| " + res->getString("RoomID"))
            << setw(15) << ("| " + to_string(res->getInt("RoomNumber")))
            << setw(18) << ("| " + to_string((int)res->getDouble("RoomPrice")))
            << setw(15) << ("| " + to_string(res->getInt("RoomFloor")))
            << setw(12) << ("| " + res->getString("CategoryID"))
            << "|\n";
    }

    if (!found) {
        cout << "\nNo rooms found matching the criteria.\n";
    }

    cout << "=========================================================================\n";
    system("pause");
}



void guestMenu(Connection* con) {
    while (true) {
        system("cls");
        int choice;
        cout << "\n----------- GUEST MENU ------------\n";
        cout << "1. Add Guest\n";
        cout << "2. View Guest Information\n";
        cout << "3. Update Guest Information\n";
        cout << "4. Delete Guest\n";
        cout << "5. Search Guest\n";
        cout << "6. Return to Staff Menu\n";
        cout << "-----------------------------------\n";
        cout << "Enter your choice: ";
        cin >> choice;

        while (cin.fail()) {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "Invalid input. Enter a number between 1 and 6:";
            cin >> choice;
        }

        switch (choice) {
        case 1:
            system("cls");
            addGuest(con);
            break;
        case 2:
            system("cls");
            viewGuest(con);
            cout << "\nPress Enter to return to Guest menu...";
            cin.ignore();  // Clear any previous newline in buffer
            cin.get();
            break;
        case 3:
            system("cls");
            updateGuest(con);
            break;
        case 4:
            system("cls");
            deleteGuest(con);
            break;
        case 5:
            system("cls");
            searchGuest(con);
            break;
        case 6:
            cout << "Returning to staff memu.\n";
            system("pause");
            system("cls");
            return;
        default:
            cout << "Invalid choice. Please enter a number between 1 and 6\n";
            system("pause");
            system("cls");
        }
    }
}

void addGuest(Connection* con) {
    while (true) {
        system("cls");
        viewGuest(con);
        cin.ignore(numeric_limits<streamsize>::max(), '\n');


        string id, name, identificationNo, telNum, email, address;

        cout << "\n----------ADD GUEST----------\n";
        cout << "Guest ID: ";
        id = generateGuestID(con);
        cout << id << endl;

        cout << "\nEnter Full Name (or type X to return to Room Menu): ";
        getline(cin, name);

        if (name == "X" || name == "x") {
            cout << "\nReturning to Room Menu...";
            cout << "\nPress Enter to continue...";
            cin.ignore();
            cin.get();
            system("cls");
            return;
        }

        cout << "\nEnter IC or Passport Number: ";
        getline(cin, identificationNo);

        cout << "\nEnter Telephone Number (01X-XXXXXXX): ";
        getline(cin, telNum);

        cout << "\nEnter Email: ";
        getline(cin, email);

        cout << "\nEnter Address: ";
        getline(cin, address);

        try {
            unique_ptr<PreparedStatement> pstmt(
                con->prepareStatement(
                    "INSERT INTO guest(GuestID, FullName, TelNumber, Email, Address, IdentificationNumber) "
                    "VALUES(?, ?, ?, ?, ?, ?)"
                )
            );

            pstmt->setString(1, id);
            pstmt->setString(2, name);
            pstmt->setString(3, telNum);
            pstmt->setString(4, email);
            pstmt->setString(5, address);
            pstmt->setString(6, identificationNo);

            pstmt->execute();

            cout << "\nGuest added successfully.\n";
        }
        catch (SQLException& e) {
            cout << "\nSQL Error: " << e.what() << endl;
        }

        char option;
        cout << "Add another guest (Y/N)? ";
        cin >> option;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        if (option != 'Y' && option != 'y') break;
    }
}

string generateGuestID(Connection* con) {
    unique_ptr<PreparedStatement> pstmt;
    unique_ptr<ResultSet> res;

    pstmt.reset(con->prepareStatement(
        "SELECT GuestID FROM guest ORDER BY GuestID DESC LIMIT 1"
    ));

    res.reset(pstmt->executeQuery());

    if (res->next()) {
        string lastID = res->getString("GuestID");  
        int number = stoi(lastID.substr(1));          
        number++;                                     

        stringstream ss;
        ss << "G" << setw(3) << setfill('0') << number; 
        return ss.str();
    }

    // If no payment record exists yet
    return "G001";
}

void viewGuest(Connection* con) {
    unique_ptr<PreparedStatement> pstmtGuest;
    unique_ptr<ResultSet> resGuest;

    pstmtGuest.reset(con->prepareStatement(
        "SELECT GuestID, FullName, IdentificationNumber, TelNumber, Email, Address "
        "FROM guest"
    ));
    resGuest.reset(pstmtGuest->executeQuery());

    cout << "\n================================================================= CURRENT GUEST LIST ================================================================\n";

    cout << left
        << setw(15) << "| Guest ID"
        << setw(25) << "| Full Name"
        << setw(25) << "| Identification No."
        << setw(18) << "| Tel Number"
        << setw(35) << "| Email"
        << setw(30) << "| Address"
        << "|\n";

    cout << string(149, '-') << "\n";

    while (resGuest->next()) {
        cout << left
            << setw(15) << ("| " + resGuest->getString("GuestID"))
            << setw(25) << ("| " + resGuest->getString("FullName"))
            << setw(25) << ("| " + resGuest->getString("IdentificationNumber"))
            << setw(18) << ("| " + resGuest->getString("TelNumber"))
            << setw(35) << ("| " + resGuest->getString("Email"))
            << setw(30) << ("| " + resGuest->getString("Address"))
            << "|\n";
    }

    cout << string(149, '=') << "\n";
}

void updateGuest(Connection* con) {
    while (true) {
        system("cls");
        cout << "Current Guest List:\n";
        viewGuest(con);

        cout << "\n===== Edit Guest Details =====\n";
        cout << "Enter the Guest ID of the guest to update (or X to return): ";

        string idToUpdate;
        cin >> idToUpdate;

        if (idToUpdate == "X" || idToUpdate == "x") {
            cout << "\nReturning to Guest Menu...\n";
            cout << "Press Enter to continue...";
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cin.get();
            system("cls");
            return;
        }

        // Check if guest exists
        unique_ptr<PreparedStatement> checkStmt(
            con->prepareStatement(
                "SELECT GuestID FROM guest WHERE GuestID = ?"
            )
        );
        checkStmt->setString(1, idToUpdate);

        unique_ptr<ResultSet> res(checkStmt->executeQuery());

        if (!res->next()) {
            cout << "\033[1;31mNo guest found with Guest ID: "
                << idToUpdate << "\033[0m\n";
            cout << "Press Enter to return...";
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cin.get();
            continue;
        }

        int choice;
        cout << "\n======== Editing Guest " << idToUpdate << " ========\n";
        cout << "1. Guest Full Name\n";
        cout << "2. Identification Number (Passport or IC)\n";
        cout << "3. Telephone Number\n";
        cout << "4. Email\n";
        cout << "5. Address\n";
        cout << "Choose an option: ";
        cin >> choice;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        switch (choice) {

        case 1: {
            cout << "Enter new Full Name: ";
            string newValue;
            getline(cin, newValue);

            auto stmt = con->prepareStatement(
                "UPDATE guest SET FullName = ? WHERE GuestID = ?"
            );
            stmt->setString(1, newValue);
            stmt->setString(2, idToUpdate);

            if (stmt->executeUpdate() > 0)
                cout << "\033[1;32mGuest Full Name updated successfully!\033[0m\n";
            break;
        }

        case 2: {
            cout << "Enter new Identification Number: ";
            string newValue;
            getline(cin, newValue);

            auto stmt = con->prepareStatement(
                "UPDATE guest SET IdentificationNumber = ? WHERE GuestID = ?"
            );
            stmt->setString(1, newValue);
            stmt->setString(2, idToUpdate);

            if (stmt->executeUpdate() > 0)
                cout << "\033[1;32mIdentification Number updated successfully!\033[0m\n";
            break;
        }

        case 3: {
            cout << "Enter new Telephone Number: ";
            string newValue;
            getline(cin, newValue);

            auto stmt = con->prepareStatement(
                "UPDATE guest SET TelNumber = ? WHERE GuestID = ?"
            );
            stmt->setString(1, newValue);
            stmt->setString(2, idToUpdate);

            if (stmt->executeUpdate() > 0)
                cout << "\033[1;32mTelephone Number updated successfully!\033[0m\n";
            break;
        }

        case 4: {
            cout << "Enter new Email: ";
            string newValue;
            getline(cin, newValue);

            auto stmt = con->prepareStatement(
                "UPDATE guest SET Email = ? WHERE GuestID = ?"
            );
            stmt->setString(1, newValue);
            stmt->setString(2, idToUpdate);

            if (stmt->executeUpdate() > 0)
                cout << "\033[1;32mEmail updated successfully!\033[0m\n";
            break;
        }

        case 5: {
            cout << "Enter new Address: ";
            string newValue;
            getline(cin, newValue);

            auto stmt = con->prepareStatement(
                "UPDATE guest SET Address = ? WHERE GuestID = ?"
            );
            stmt->setString(1, newValue);
            stmt->setString(2, idToUpdate);

            if (stmt->executeUpdate() > 0)
                cout << "\033[1;32mAddress updated successfully!\033[0m\n";
            break;
        }

        default:
            cout << "\033[1;31mInvalid option!\033[0m\n";
        }

        cout << "\nDo you want to update another guest (Y/N)? ";
        char option;
        cin >> option;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        if (option != 'Y' && option != 'y') {
            break;
        }
    }
}

void deleteGuest(Connection* con) {
    while (true) {
        system("cls");
        unique_ptr<PreparedStatement> listStmt(
            con->prepareStatement(
                "SELECT g.GuestID, g.FullName, g.IdentificationNumber, "
                "g.TelNumber, g.Email, g.Address "
                "FROM guest g "
                "LEFT JOIN reservation r ON g.GuestID = r.GuestID "
                "WHERE r.GuestID IS NULL"
            )
        );
        unique_ptr<ResultSet> res(listStmt->executeQuery());

        cout << "\n============================================================= GUEST WITHOUT RESERVATION =============================================================\n";
        cout << left
            << setw(15) << "| Guest ID"
            << setw(25) << "| Full Name"
            << setw(25) << "| Identification No."
            << setw(18) << "| Tel Number"
            << setw(35) << "| Email"
            << setw(30) << "| Address"
            << "|\n";
        cout << string(149, '-') << "\n";

        bool found = false;
        while (res->next()) {
            found = true;
            cout << left
                << setw(15) << ("| " + res->getString("GuestID"))
                << setw(25) << ("| " + res->getString("FullName"))
                << setw(25) << ("| " + res->getString("IdentificationNumber"))
                << setw(18) << ("| " + res->getString("TelNumber"))
                << setw(35) << ("| " + res->getString("Email"))
                << setw(30) << ("| " + res->getString("Address"))
                << "|\n";
        }

        string idToDelete;
        cout << "\nEnter the Guest ID of the guest to delete (or X to return): ";
        cin >> idToDelete;

        if (idToDelete == "X" || idToDelete == "x") {
            cout << "Returning to Guest Menu...\nPress Enter to continue...";
            cin.ignore();
            cin.get();
            system("cls");
            return;
        }

        // === Check if Guest Has  Reservation ===
        unique_ptr<PreparedStatement> checkStmt(
            con->prepareStatement(
                "SELECT COUNT(*) AS total FROM reservation WHERE GuestID = ?"
            )
        );
        checkStmt->setString(1, idToDelete);
        unique_ptr<ResultSet> rs(checkStmt->executeQuery());

        rs->next();
        if (rs->getInt("total") > 0) {
            cout << "\n\033[1;31mError: Guest cannot be deleted because they have existing reservations.\033[0m\n";
            cout << "Press Enter to continue...";
            cin.ignore();
            cin.get();
            continue;
        }

        // === Perform Delete ===
        unique_ptr<PreparedStatement> pstmt(
            con->prepareStatement("DELETE FROM guest WHERE GuestID = ?")
        );
        pstmt->setString(1, idToDelete);

        int affected = pstmt->executeUpdate();

        if (affected > 0) {
            cout << "\033[1;32mGuest deleted successfully!\033[0m\n";
        }
        else {
            cout << "\033[1;31mFailed to delete guest. Guest ID not found.\033[0m\n";
        }

        // === Delete Again or Return ===
        int opt;
        cout << "\n1. Delete another guest\n2. Return to Guest Menu\nChoose: ";
        cin >> opt;

        if (opt != 1) {
            system("cls");
            break;
        }
    }
}

void searchGuest(Connection* con) {
    while (true) {
        system("cls");

        int option;
        cout << "\n========== Search Guest ==========\n";
        cout << "1. Search by Guest ID\n";
        cout << "2. Search by Guest Name\n";
        cout << "3. Search by IC / Passport\n";
        cout << "4. Search by Telephone Number\n";
        cout << "5. Return to Guest Menu\n";
        cout << "Enter option: ";
        cin >> option;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        string input;
        string sql;

        if (option == 1) {
            cout << "Enter Guest ID: ";
            getline(cin, input);
            sql = "WHERE GuestID = ?";
        }
        else if (option == 2) {
            cout << "Enter Guest Name: ";
            getline(cin, input);
            sql = "WHERE FullName LIKE ?";
            input = "%" + input + "%";
        }
        else if (option == 3) {
            cout << "Enter IC / Passport: ";
            getline(cin, input);
            sql = "WHERE IdentificationNumber = ?";
        }
        else if (option == 4) {
            cout << "Enter Telephone Number: ";
            getline(cin, input);
            sql = "WHERE TelNumber = ?";
        } else if (option == 5) {
            cout << "Returning to guest menu...\n";
            system("pause");
            return;
        }
        else {
            cout << "Invalid choice!\n";
            system("pause");
            continue;
        }

        unique_ptr<PreparedStatement> pstmt(
            con->prepareStatement(
                "SELECT GuestID, FullName, IdentificationNumber, TelNumber, Email, Address "
                "FROM guest " + sql
            )
        );

        pstmt->setString(1, input);

        unique_ptr<ResultSet> res(pstmt->executeQuery());

        cout << "\n===================================================================== GUEST FOUND ===================================================================\n";
        cout << left
            << setw(15) << "| Guest ID"
            << setw(25) << "| Full Name"
            << setw(25) << "| Identification No."
            << setw(18) << "| Tel Number"
            << setw(35) << "| Email"
            << setw(30) << "| Address"
            << "|\n";
        cout << string(149, '-') << "\n";

        bool found = false;
        while (res->next()) {
            found = true;
            cout << left
                << setw(15) << ("| " + res->getString("GuestID"))
                << setw(25) << ("| " + res->getString("FullName"))
                << setw(25) << ("| " + res->getString("IdentificationNumber"))
                << setw(18) << ("| " + res->getString("TelNumber"))
                << setw(35) << ("| " + res->getString("Email"))
                << setw(30) << ("| " + res->getString("Address"))
                << "|\n";
        }

        if (!found)
            cout << "| No guest found |\n";

        cout << string(149, '=') << "\n";
        system("pause");
    }
}

void reservationMenu(Connection* con) {
    while (true) {
        int choice;
        system("cls"); 
        cout << "\n------------ RESERVATION MENU ------------\n";
        cout << "1. Add Booking\n";
        cout << "2. View Booking History\n";
        cout << "3. Modify Reservation Status\n";
        cout << "4. Delete Booking\n";
        cout << "5. Search Booking\n";
        cout << "6. Return to Staff Menu\n";
        cout << "------------------------------------------\n";
        cout << "Enter your choice: ";
        cin >> choice;

        while (cin.fail()) {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "Invalid input. Enter a number between 1 and 6:";
            cin >> choice;
        }

        switch (choice) {
        case 1:
            system("cls");
            addBooking(con);
            break;
        case 2:
            system("cls");
            viewBookingHistory(con);
            break;
        case 3:
            system("cls");
            modifyReservationStatus(con);
            break;
        case 4:
            system("cls");
            deleteBooking(con);
            break;
        case 5:
            system("cls");
            searchBooking(con);
            break;
        case 6:
            cout << "Logging out...\nReturning to staff memu.\n";
            system("pause");
            system("cls");
            return;
        default:
            cout << "Invalid choice. Please enter a number between 1 and 6\n";
            system("pause");
            system("cls");
        }
    }
}

void addBooking(Connection* con) {
    while (true) {
        system("cls");
        //show available room
        unique_ptr<PreparedStatement> pstmtRoom;
        unique_ptr<ResultSet> resRoom;

        pstmtRoom.reset(con->prepareStatement(
            "SELECT RoomID, RoomNumber, RoomPrice, RoomStatus, RoomFloor, RoomCapacity, CategoryID FROM room WHERE RoomStatus = 'Available' "
        ));

        resRoom.reset(pstmtRoom->executeQuery());

        cout << "\n==================================================== ROOM LIST =====================================================\n";
        cout << left
            << setw(12) << "| Room ID"
            << setw(16) << "| Room Number"
            << setw(18) << "| Room Price(RM)"
            << setw(18) << "| Room Status"
            << setw(15) << "| Room Floor"
            << setw(18) << "| Room Capacity"
            << setw(18) << "| Room Category"
            << "|\n";
        cout << "--------------------------------------------------------------------------------------------------------------------\n";

        while (resRoom->next()) {
            cout << left
                << setw(12) << ("| " + resRoom->getString("RoomID"))
                << setw(16) << ("| " + to_string(resRoom->getInt("RoomNumber")))
                << setw(18) << ("| " + to_string((int)resRoom->getDouble("RoomPrice")))
                << setw(18) << ("| " + resRoom->getString("RoomStatus"))
                << setw(15) << ("| " + to_string(resRoom->getInt("RoomFloor")))
                << setw(18) << ("| " + to_string(resRoom->getInt("RoomCapacity")))
                << setw(18) << ("| " + resRoom->getString("CategoryID"))
                << "|\n";
        }

        cout << "====================================================================================================================\n";

        //show guest without reservation
        unique_ptr<PreparedStatement> pstmtGuest;
        unique_ptr<ResultSet> resGuest;

        pstmtGuest.reset(con->prepareStatement(
            "SELECT g.GuestID, g.FullName, g.IdentificationNumber, "
            "       g.TelNumber, g.Email, g.Address "
            "FROM guest g "
            "WHERE NOT EXISTS ( "
            "    SELECT 1 FROM reservation r "
            "    WHERE r.GuestID = g.GuestID "
            "      AND r.ReservationStatus IN ('Confirmed', 'Checked-In') "
            ")"
        ));

        resGuest.reset(pstmtGuest->executeQuery());

        cout << "\n============================================================== GUEST WITHOUT RESERVATION ============================================================\n";

        cout << left
            << setw(15) << "| Guest ID"
            << setw(25) << "| Full Name"
            << setw(25) << "| Identification No."
            << setw(18) << "| Tel Number"
            << setw(35) << "| Email"
            << setw(30) << "| Address"
            << "|\n";

        cout << string(149, '-') << "\n";

        while (resGuest->next()) {
            cout << left
                << setw(15) << ("| " + resGuest->getString("GuestID"))
                << setw(25) << ("| " + resGuest->getString("FullName"))
                << setw(25) << ("| " + resGuest->getString("IdentificationNumber"))
                << setw(18) << ("| " + resGuest->getString("TelNumber"))
                << setw(35) << ("| " + resGuest->getString("Email"))
                << setw(30) << ("| " + resGuest->getString("Address"))
                << "|\n";
        }

        cout << string(149, '=') << "\n";

        string checkInDate, checkOutDate, status, roomID, guestID, staffID;
        int totalNights;

        cout << "\n----------ADD RESERVATION----------\n";
        string id = generateReservationID(con);
        cout << "Reservation ID: " << id << endl;

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        cout << "\nEnter Check-In Date (YYYY-MM-DD) (Or X to return): ";
        getline(cin, checkInDate);

        if (checkInDate == "X" || checkInDate == "x") {
            cout << "Returning to Reservation Menu...\nPress Enter to continue...";
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cin.get();
            system("cls");
            return;
        }

        cout << "\nEnter Check-Out Date (YYYY-MM-DD): ";
        getline(cin, checkOutDate);

        cout << "\nEnter Total Nights: ";
        cin >> totalNights;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        cout << "\n-------Reservation Status-------\n";
        cout << "(Pending, Confirmed, Checked-In, Checked-Out, Cancelled)\n";
        cout << "Choose Reservation Status: ";
        getline(cin, status);

        cout << "\nEnter Room ID: ";
        getline(cin, roomID);

        cout << "\nEnter Guest ID: ";
        getline(cin, guestID);

        cout << "\nEnter Staff ID: ";
        getline(cin, staffID);

        if (!checkRoomAvailability(con, roomID, checkInDate, checkOutDate)) {
            cout << "\n\033[1;31mERROR: Room is already booked during the selected dates!\033[0m\n";
            cout << "Please choose a different date or room.\n";
            cout << "Press Enter to continue...";
            cin.get();
            continue; // Return to the loop, it does not insert data.
        }

        unique_ptr<PreparedStatement> pstmt(
    con->prepareStatement(
        "INSERT INTO reservation "
        "(ReservationID, CheckInDate, CheckOutDate, TotalNights, "
        "ReservationStatus, RoomID, GuestID, StaffID) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?)"
    )
);

        pstmt->setString(1, id);
        pstmt->setString(2, checkInDate);
        pstmt->setString(3, checkOutDate);
        pstmt->setInt(4, totalNights);
        pstmt->setString(5, status);
        pstmt->setString(6, roomID);
        pstmt->setString(7, guestID);
        pstmt->setString(8, staffID);

        pstmt->execute();

        cout << "\n\033[1;32mReservation added successfully!\033[0m\n";

        char option;
        cout << "Do you want to add another reservation (Y|N)? ";
        cin >> option;

        if (toupper(option) != 'Y')
            break;
    }
}

string generateReservationID(Connection* con) {
    unique_ptr<PreparedStatement> pstmt;
    unique_ptr<ResultSet> res;

    pstmt.reset(con->prepareStatement(
        "SELECT ReservationID FROM reservation ORDER BY ReservationID DESC LIMIT 1"
    ));
    res.reset(pstmt->executeQuery());

    if (res->next()) {
        string lastID = res->getString("ReservationID"); // Res001

        // Safety check
        if (lastID.length() < 4 || lastID.substr(0, 3) != "Res") {
            return "Res001";
        }

        int number = stoi(lastID.substr(3)); // "001" → 1
        number++;

        stringstream ss;
        ss << "Res" << setw(3) << setfill('0') << number; // Res002
        return ss.str();
    }

    // No reservation yet
    return "Res001";
}

bool checkRoomAvailability(Connection* con, string roomID, string checkIn, string checkOut) {
    unique_ptr<PreparedStatement> pstmt(
        con->prepareStatement(
            "SELECT ReservationID FROM reservation "
            "WHERE RoomID = ? "
            "AND NOT (CheckOutDate <= ? OR CheckInDate >= ?)"
        )
    );

    pstmt->setString(1, roomID);
    pstmt->setString(2, checkIn);
    pstmt->setString(3, checkOut);

    unique_ptr<ResultSet> res(pstmt->executeQuery());

    return !res->next();  // true = available, false = not available
}

void viewBookingHistory(Connection* con) {
    system("cls");
    cout << "\n====== BOOKING HISTORY ======\n";

    bool searchByGuestID = false;
    string guestID;

    cout << "Do you want to filter by Guest ID? (Y|N): ";
    char filterChoice;
    cin >> filterChoice;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    if (toupper(filterChoice) == 'Y') {
        searchByGuestID = true;
        cout << "Enter Guest ID to search: ";
        getline(cin, guestID);
    }

    unique_ptr<PreparedStatement> pstmt;

    if (searchByGuestID) {
        pstmt.reset(con->prepareStatement(
            "SELECT r.ReservationID, g.FullName, r.CheckInDate, r.CheckOutDate, "
            "r.TotalNights, r.ReservationStatus, r.RoomID, r.GuestID, r.StaffID "
            "FROM reservation r "
            "JOIN guest g ON r.GuestID = g.GuestID "
            "WHERE r.GuestID = ? "
            "ORDER BY r.CheckInDate ASC"
        ));
        pstmt->setString(1, guestID);
    }
    else {
        pstmt.reset(con->prepareStatement(
            "SELECT r.ReservationID, g.FullName, r.CheckInDate, r.CheckOutDate, "
            "r.TotalNights, r.ReservationStatus, r.RoomID, r.GuestID, r.StaffID "
            "FROM reservation r "
            "JOIN guest g ON r.GuestID = g.GuestID "
            "ORDER BY r.CheckInDate ASC"
        ));
    }

    unique_ptr<ResultSet> res(pstmt->executeQuery());

    cout << "\n========================================================= BOOKING REPORT ==========================================================\n";
    cout << "+---------------+----------------------+---------------------+---------------------+---------------+----------+-------------------+\n";
    cout << "| ReservationID | Guest Name           | Check-in Date       | Check-out Date      | Total Nights  | Room ID  | Staff ID          |\n";
    cout << "+---------------+----------------------+---------------------+---------------------+---------------+----------+-------------------+\n";

    bool found = false;

    while (res->next()) {
        found = true;

        string reservationID = res->getString("ReservationID");
        string fullName = res->getString("FullName").substr(0, 20);
        string checkIn = res->getString("CheckInDate");
        string checkOut = res->isNull("CheckOutDate")
            ? "Not Checked Out"
            : res->getString("CheckOutDate");
        int totalNights = res->getInt("TotalNights");
        string roomID = res->getString("RoomID");
        string staffID = res->getString("StaffID");

        cout << "| " << setw(13) << left << reservationID << " | "
            << setw(20) << left << fullName << " | "
            << setw(19) << left << checkIn << " | "
            << setw(19) << left << checkOut << " | "
            << setw(13) << left << totalNights << " | "
            << setw(8) << left << roomID << " | "
            << setw(17) << left << staffID << " |\n";
    }

    cout << "+---------------+----------------------+---------------------+---------------------+---------------+----------+-------------------+\n";

    if (!found) {
        if (searchByGuestID) {
            cout << "\n\033[1;33mNo booking history found for Guest ID: "
                << guestID << "\033[0m\n";
        }
        else {
            cout << "\n\033[1;33mNo booking records found.\033[0m\n";
        }
    }

    cout << "\nPress Enter to return...";
    cin.get();
    system("cls");
}

void modifyReservationStatus(Connection* con) {
    while (true) {
        system("cls");

        // ===================== DISPLAY ALL RESERVATIONS =====================
        unique_ptr<PreparedStatement> pstmtRes(
            con->prepareStatement(
                "SELECT ReservationID, CheckInDate, CheckOutDate, TotalNights, "
                "ReservationStatus, RoomID, GuestID, StaffID FROM reservation"
            )
        );

        unique_ptr<ResultSet> resRes(pstmtRes->executeQuery());

        cout << "\n=============================================== RESERVATION LIST ===============================================\n";
        cout << left
            << setw(15) << "| ReservationID"
            << setw(15) << "| Check-In"
            << setw(15) << "| Check-Out"
            << setw(10) << "| Nights"
            << setw(20) << "| Status"
            << setw(10) << "| Room"
            << setw(15) << "| Guest"
            << setw(10) << "| Staff"
            << "|\n";
        cout << "--------------------------------------------------------------------------------------------------------------\n";

        while (resRes->next()) {
            cout << left
                << setw(15) << ("| " + resRes->getString("ReservationID"))
                << setw(15) << ("| " + resRes->getString("CheckInDate"))
                << setw(15) << ("| " + resRes->getString("CheckOutDate"))
                << setw(10) << ("| " + to_string(resRes->getInt("TotalNights")))
                << setw(20) << ("| " + resRes->getString("ReservationStatus"))
                << setw(10) << ("| " + resRes->getString("RoomID"))
                << setw(15) << ("| " + resRes->getString("GuestID"))
                << setw(10) << ("| " + resRes->getString("StaffID"))
                << "|\n";
        }

        cout << "==============================================================================================================\n";

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        string ResID;
        cout << "\n---------- MODIFY RESERVATION STATUS ----------\n";
        cout << "Enter Reservation ID (or X to return): ";
        getline(cin, ResID);

        if (ResID == "X" || ResID == "x") {
            system("cls");
            return;
        }

        // ===================== VALIDATE RESERVATION =====================
        unique_ptr<PreparedStatement> checkStmt(
            con->prepareStatement(
                "SELECT ReservationStatus, RoomID FROM reservation WHERE ReservationID = ?"
            )
        );
        checkStmt->setString(1, ResID);
        unique_ptr<ResultSet> res(checkStmt->executeQuery());

        if (!res->next()) {
            cout << "\033[1;31mNo reservation found!\033[0m\n";
            cout << "Press Enter to continue...";
            cin.get();
            continue;
        }

        string roomID = res->getString("RoomID");
        cout << "\nCurrent Status: " << res->getString("ReservationStatus") << endl;

        // ===================== STATUS MENU =====================
        int choice;
        cout << "\n====== RESERVATION STATUS MENU ======\n";
        cout << "1. Pending\n2. Confirmed\n3. Checked-In\n4. Checked-Out\n5. Cancelled\n";
        cout << "Choose option: ";
        cin >> choice;
        cin.ignore();

        string newStatus;
        switch (choice) {
        case 1: newStatus = "Pending"; break;
        case 2: newStatus = "Confirmed"; break;
        case 3: newStatus = "Checked-In"; break;
        case 4: newStatus = "Checked-Out"; break;
        case 5: newStatus = "Cancelled"; break;
        default:
            cout << "\033[1;31mInvalid choice!\033[0m\n";
            cout << "Press Enter to continue...";
            cin.get();
            continue;
        }

        // ===================== UPDATE RESERVATION =====================
        {
            unique_ptr<PreparedStatement> updateStmt(
                con->prepareStatement(
                    "UPDATE reservation SET ReservationStatus = ? WHERE ReservationID = ?"
                )
            );
            updateStmt->setString(1, newStatus);
            updateStmt->setString(2, ResID);
            updateStmt->executeUpdate();
        }

        cout << "\n\033[1;32mReservation status updated to " << newStatus << "!\033[0m\n";

        // ===================== UPDATE ROOM =====================
        if (newStatus == "Checked-In") {
            unique_ptr<PreparedStatement> updateRoom(
                con->prepareStatement("UPDATE room SET RoomStatus='Occupied' WHERE RoomID=?")
            );
            updateRoom->setString(1, roomID);
            updateRoom->executeUpdate();
            cout << "Room status updated to Occupied.\n";
        }
        else if (newStatus == "Checked-Out" || newStatus == "Cancelled") {
            unique_ptr<PreparedStatement> updateRoom(
                con->prepareStatement("UPDATE room SET RoomStatus='Available' WHERE RoomID=?")
            );
            updateRoom->setString(1, roomID);
            updateRoom->executeUpdate();
            cout << "Room status updated to Available.\n";
        }

        // ===================== REPEAT OPTION =====================
        int opt;
        cout << "\n1. Modify another reservation\n2. Return to Menu\nChoose: ";
        cin >> opt;
        cin.ignore();

        if (opt != 1) {
            system("cls");
            return;
        }
    }
}

void deleteBooking(Connection* con) {
    while (true) {
        system("cls");

        // ===================== DISPLAY ALL RESERVATIONS =====================
        unique_ptr<PreparedStatement> pstmtRes(
            con->prepareStatement(
                "SELECT ReservationID, CheckInDate, CheckOutDate, TotalNights, "
                "ReservationStatus, RoomID, GuestID, StaffID FROM reservation"
            )
        );

        unique_ptr<ResultSet> resRes(pstmtRes->executeQuery());

        cout << "\n=============================================== RESERVATION LIST ===============================================\n";
        cout << left
            << setw(15) << "| ReservationID"
            << setw(15) << "| Check-In"
            << setw(15) << "| Check-Out"
            << setw(10) << "| Nights"
            << setw(20) << "| Status"
            << setw(10) << "| Room"
            << setw(15) << "| Guest"
            << setw(10) << "| Staff"
            << "|\n";
        cout << "--------------------------------------------------------------------------------------------------------------\n";

        while (resRes->next()) {
            cout << left
                << setw(15) << ("| " + resRes->getString("ReservationID"))
                << setw(15) << ("| " + resRes->getString("CheckInDate"))
                << setw(15) << ("| " + resRes->getString("CheckOutDate"))
                << setw(10) << ("| " + to_string(resRes->getInt("TotalNights")))
                << setw(20) << ("| " + resRes->getString("ReservationStatus"))
                << setw(10) << ("| " + resRes->getString("RoomID"))
                << setw(15) << ("| " + resRes->getString("GuestID"))
                << setw(10) << ("| " + resRes->getString("StaffID"))
                << "|\n";
        }

        cout << "==============================================================================================================\n";

        // ===================== INPUT =====================
        string idToDelete;
        cout << "\nEnter Reservation ID to delete (or X to return): ";
        cin >> idToDelete;

        if (toupper(idToDelete[0]) == 'X') {
            cout << "Returning to Reservation Menu...\nPress Enter to continue...";
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cin.get();
            system("cls");
            return;
        }

        // ===================== CHECK STATUS =====================
        unique_ptr<PreparedStatement> pstmtStatus(
            con->prepareStatement(
                "SELECT ReservationStatus FROM reservation WHERE ReservationID = ?"
            )
        );
        pstmtStatus->setString(1, idToDelete);

        unique_ptr<ResultSet> resStatus(pstmtStatus->executeQuery());

        if (!resStatus->next()) {
            cout << "\n\033[1;31mReservation ID not found.\033[0m\n";
            cout << "Press Enter to continue...";
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cin.get();
            continue;
        }

        string status = resStatus->getString("ReservationStatus");

        if (status == "Checked-In") {
            cout << "\n\033[1;31mError: Checked-In reservations cannot be deleted.\033[0m\n";
            cout << "Press Enter to continue...";
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cin.get();
            continue;
        }

        // ===================== DELETE =====================
        unique_ptr<PreparedStatement> pstmtDelete(
            con->prepareStatement(
                "DELETE FROM reservation WHERE ReservationID = ?"
            )
        );
        pstmtDelete->setString(1, idToDelete);

        int affected = pstmtDelete->executeUpdate();

        if (affected > 0) {
            cout << "\n\033[1;32mReservation deleted successfully!\033[0m\n";
        }
        else {
            cout << "\n\033[1;31mFailed to delete reservation.\033[0m\n";
        }

        // ===================== REPEAT MENU =====================
        int opt;
        cout << "\n1. Delete another reservation\n2. Return to Reservation Menu\nChoose: ";
        cin >> opt;

        if (opt != 1) {
            system("cls");
            break;
        }
    }
}


void searchBooking(Connection* con) {
    while (true) {
        system("cls");

        int option;
        cout << "\n========== Search Reservation ==========\n";
        cout << "1. Search by Guest ID\n";
        cout << "2. Search by Room ID\n";
        cout << "3. Search by Reservation Status\n";
        cout << "4. Return to Reservation Menu\n";
        cout << "Enter option: ";
        cin >> option;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        switch (option) {

        case 1: {
            viewGuest(con);

            unique_ptr<PreparedStatement> pstmt;
            unique_ptr<ResultSet> res;
            string id;

            cout << "\n--------------- SEARCH RESERVATION ----------------\n";
            cout << "Enter Guest ID to Search: ";
            getline(cin, id);

            pstmt.reset(con->prepareStatement(
                "SELECT ReservationID, CheckInDate, CheckOutDate, TotalNights, ReservationStatus, RoomID, StaffID "
                "FROM reservation "
                "WHERE GuestID = ? "
            ));
            pstmt->setString(1, id);

            res.reset(pstmt->executeQuery());

            cout << "====================================== RESERVATION FOUND =======================================\n";

            cout << left
                << setw(15) << "| ReservationID"
                << setw(15) << "| Check-In"
                << setw(15) << "| Check-Out"
                << setw(10) << "| Nights"
                << setw(20) << "| Status"
                << setw(10) << "| Room"
                << setw(10) << "| Staff"
                << "|\n";
            cout << "------------------------------------------------------------------------------------------------\n";

            bool found = false;
            while (res->next()) {
                found = true;
                cout << left
                    << setw(15) << ("| " + res->getString("ReservationID"))
                    << setw(15) << ("| " + res->getString("CheckInDate"))
                    << setw(15) << ("| " + res->getString("CheckOutDate"))
                    << setw(10) << ("| " + to_string(res->getInt("TotalNights")))
                    << setw(20) << ("| " + res->getString("ReservationStatus"))
                    << setw(10) << ("| " + res->getString("RoomID"))
                    << setw(10) << ("| " + res->getString("StaffID"))
                    << "|\n";
            }

            if (!found) {
                cout << "\nNo reservation found matching the criteria.\n";
            }

            cout << "================================================================================================\n";
            system("pause");
            break;
        }

        case 2: {
            viewAllRooms(con);

            unique_ptr<PreparedStatement> pstmt;
            unique_ptr<ResultSet> res;
            string id;

            cout << "\n--------------- SEARCH RESERVATION ----------------\n";
            cout << "Enter Room ID to Search: ";
            getline(cin, id);

            pstmt.reset(con->prepareStatement(
                "SELECT ReservationID, CheckInDate, CheckOutDate, TotalNights, ReservationStatus, GuestID, StaffID "
                "FROM reservation "
                "WHERE RoomID = ? "
            ));
            pstmt->setString(1, id);

            res.reset(pstmt->executeQuery());

            system("cls");
            cout << "====================================== RESERVATION FOUND =======================================\n";

            cout << left
                << setw(15) << "| ReservationID"
                << setw(15) << "| Check-In"
                << setw(15) << "| Check-Out"
                << setw(10) << "| Nights"
                << setw(20) << "| Status"
                << setw(10) << "| Guest"
                << setw(10) << "| Staff"
                << "|\n";
            cout << "------------------------------------------------------------------------------------------------\n";

            bool found = false;
            while (res->next()) {
                found = true;
                cout << left
                    << setw(15) << ("| " + res->getString("ReservationID"))
                    << setw(15) << ("| " + res->getString("CheckInDate"))
                    << setw(15) << ("| " + res->getString("CheckOutDate"))
                    << setw(10) << ("| " + to_string(res->getInt("TotalNights")))
                    << setw(20) << ("| " + res->getString("ReservationStatus"))
                    << setw(10) << ("| " + res->getString("GuestID"))
                    << setw(10) << ("| " + res->getString("StaffID"))
                    << "|\n";
            }

            if (!found) {
                cout << "\nNo reservation found matching the criteria.\n";
            }

            cout << "================================================================================================\n";
            system("pause");
            break;
        }

        case 3: {
            unique_ptr<PreparedStatement> pstmt;
            unique_ptr<ResultSet> res;
            string status;

            int choice;
            cout << "\n====== Reservation Status to Search ======\n";
            cout << "1. Pending\n";
            cout << "2. Checked-In\n";
            cout << "3. Checked-Out\n";
            cout << "4. Cancelled\n";
            cout << "Choose option: ";
            cin >> choice;
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            if (choice == 1) status = "Pending";
            else if (choice == 2) status = "Checked-In";
            else if (choice == 3) status = "Checked-Out";
            else if (choice == 4) status = "Cancelled";
            else {
                cout << "\nNo reservation found matching the criteria.\n";
                system("pause");
                break;
            }

            pstmt.reset(con->prepareStatement(
                "SELECT ReservationID, CheckInDate, CheckOutDate, TotalNights, RoomID, GuestID, StaffID "
                "FROM reservation "
                "WHERE ReservationStatus = ? "
            ));
            pstmt->setString(1, status);

            res.reset(pstmt->executeQuery());

            system("cls");

            if (res->next()) {

                cout << "===================================== RESERVATION FOUND ==============================\n";

                cout << left
                    << setw(15) << "| ReservationID"
                    << setw(15) << "| Check-In"
                    << setw(15) << "| Check-Out"
                    << setw(10) << "| Nights"
                    << setw(10) << "| Room"
                    << setw(10) << "| Guest"
                    << setw(10) << "| Staff"
                    << "|\n";
                cout << "--------------------------------------------------------------------------------------\n";

                do {
                    cout << left
                        << setw(15) << ("| " + res->getString("ReservationID"))
                        << setw(15) << ("| " + res->getString("CheckInDate"))
                        << setw(15) << ("| " + res->getString("CheckOutDate"))
                        << setw(10) << ("| " + to_string(res->getInt("TotalNights")))
                        << setw(10) << ("| " + res->getString("RoomID"))
                        << setw(10) << ("| " + res->getString("GuestID"))
                        << setw(10) << ("| " + res->getString("StaffID"))
                        << "|\n";
                } while (res->next());

                cout << "======================================================================================\n";
            }
            else {
                cout << "\nNo reservation found matching the criteria.\n";
            }

            system("pause");
            break;

        }

        case 4:
            cout << "Returning to reservation menu...\n";
            system("pause");
            return;

        default:
            cout << "Invalid option.\n";
            system("pause");
        }
    }
}

void paymentMenu(Connection* con, string staffID) {
    string resIDtoPay;

    // ===================== DISPLAY RESERVATIONS READY FOR BILLING =====================
    unique_ptr<PreparedStatement> pstmtRes(
        con->prepareStatement(
            "SELECT r.ReservationID, r.RoomID, r.TotalNights, g.FullName "
            "FROM reservation r "
            "JOIN guest g ON r.GuestID = g.GuestID "
            "WHERE r.ReservationStatus = 'Checked-Out' "
            "AND r.ReservationID NOT IN (SELECT ReservationID FROM payment)"
        )
    );

    unique_ptr<ResultSet> resRes(pstmtRes->executeQuery());

    cout << "\n=================== RESERVATIONS READY FOR BILLING ====================\n";
    cout << left
        << setw(15) << "| ReservationID"
        << setw(15) << "| Room ID"
        << setw(15) << "| Total Nights"
        << setw(25) << "| Guest Name"
        << "|\n";
    cout << "-----------------------------------------------------------------------\n";

    bool hasReservation = false;
    while (resRes->next()) {
        hasReservation = true;
        cout << left
            << setw(15) << ("| " + resRes->getString("ReservationID"))
            << setw(15) << ("| " + resRes->getString("RoomID"))
            << setw(15) << ("| " + to_string(resRes->getInt("TotalNights")))
            << setw(25) << ("| " + resRes->getString("FullName"))
            << "|\n";
    }
    cout << "=======================================================================\n";

    if (!hasReservation) {
        cout << "\nNo reservations available for billing.\n";
        system("pause");
        return;
    }

    // ===================== SELECT RESERVATION =====================
    cout << "\nEnter Reservation ID to process payment (X to return): ";
    cin >> resIDtoPay;

    if (resIDtoPay == "X" || resIDtoPay == "x")
        return;

    // ===================== PROCEED TO BILL → PAYMENT → RECEIPT =====================
    paymentAndInvoice(con, resIDtoPay, staffID);
}

double generateBill(Connection* con, string resIDtoPay, string& extraDesc, double& extraAmount) {
    while (true) {
        // ===================== CALCULATE ROOM TOTAL =====================
        unique_ptr<PreparedStatement> pstmtCal(
            con->prepareStatement(
                "SELECT SUM(rm.RoomPrice * r.TotalNights) AS RoomTotal "
                "FROM reservation r "
                "JOIN room rm ON r.RoomID = rm.RoomID "
                "WHERE r.ReservationID = ?"
            )
        );
        pstmtCal->setString(1, resIDtoPay);

        unique_ptr<ResultSet> resCal(pstmtCal->executeQuery());

        if (!resCal->next()) {
            cout << "\nError calculating room subtotal.\n";
            system("pause");
            return 0.0;
        }

        double roomTotal = resCal->getDouble("RoomTotal");

        // ===================== EXTRA CHARGES =====================
        cout << "\nAre there any extra charges?";
        cout << "\nExamples: late checkout fee, minibar, damage fee.";
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        cout << "\n\nEnter description (or NONE): ";
        getline(cin, extraDesc);

        cout << "\nExtra Charges Amount (0 if none): ";
        cin >> extraAmount;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        // ===================== TOTAL =====================
        double subtotal = roomTotal + extraAmount;
        double serviceCharge = subtotal * 0.1;
        double totalAmount = subtotal + serviceCharge;

        // ===================== DISPLAY BILL =====================
        unique_ptr<PreparedStatement> pstmtBill(
            con->prepareStatement(
                "SELECT re.ReservationID, g.GuestID, g.FullName, r.RoomNumber, "
                "c.CategoryName, re.CheckInDate, re.CheckOutDate, re.TotalNights "
                "FROM reservation re "
                "JOIN guest g ON re.GuestID = g.GuestID "
                "JOIN room r ON re.RoomID = r.RoomID "
                "JOIN category c ON r.CategoryID = c.CategoryID "
                "WHERE re.ReservationID = ?"
            )
        );
        pstmtBill->setString(1, resIDtoPay);

        unique_ptr<ResultSet> resBill(pstmtBill->executeQuery());

        while (resBill->next()) {
            cout << "\n\n\n====================================================";
            cout << "\n                 Xuan Serenity Hotel                ";
            cout << "\n              Goodyear Court 8, USJ 14,             ";
            cout << "\n                 47630 Subang Jaya                  ";
            cout << "\nTel: +6018 392 3831 | www.xuanserenityhotel.com";
            cout << "\n====================================================";
            cout << "\n                   HOTEL INVOICE                    ";
            cout << "\n                 (PAYMENT PENDING)                  ";
            cout << "\n----------------------------------------------------";
            cout << "\nReservation ID: " << resBill->getString("ReservationID");
            cout << "\nDate Issued: " << setCurrentDate();
            cout << "\n----------------------------------------------------";
            cout << "\nGuest ID: " << resBill->getString("GuestID");
            cout << "\nGuest Name: " << resBill->getString("FullName");
            cout << "\nRoom Number: " << resBill->getInt("RoomNumber");
            cout << "\nRoom Type: " << resBill->getString("CategoryName");
            cout << "\n----------------------------------------------------";
            cout << "\nCheck In Date: " << resBill->getString("CheckInDate");
            cout << "\nCheck Out Date: " << resBill->getString("CheckOutDate");
            cout << "\nTotal Nights: " << resBill->getInt("TotalNights");
            cout << "\n----------------------------------------------------\n";
            cout << "\n----------------------------------------------------\n";
            cout << setw(40) << "Description";
            cout << setw(10) << "Amount(RM)";
            cout << "\n----------------------------------------------------\n";
            cout << setw(44)
                << ("Room Charge (" + resBill->getString("CategoryName") + ")");
            cout << setw(10) << roomTotal << endl;
            cout << setw(44) << extraDesc;
            cout << setw(10) << extraAmount;
            cout << "\n----------------------------------------------------";
            cout << setw(45) << "\nSubtotal: ";
            cout << setw(10) << subtotal << endl;
            cout << setw(45) << "\nService Charge(10%): " << serviceCharge << endl;
            cout << "\n----------------------------------------------------";
            cout << setw(45) << "\nTOTAL AMOUNT DUE" << totalAmount << endl;
            cout << "\n----------------------------------------------------";
            cout << "\n      Please proceed to the counter or payment      ";
            cout << "\n           system to complete your payment";
            cout << "\n                      Thank you";
            cout << "\n====================================================";
        }
        return totalAmount;
    }
}

string setCurrentDate() {
    auto now = std::chrono::system_clock::now();
    std::time_t today = std::chrono::system_clock::to_time_t(now);

    std::tm localDate;
    localtime_s(&localDate, &today);  

    std::ostringstream oss;
    oss << std::put_time(&localDate, "%Y-%m-%d");
    return oss.str();
}

string generatePaymentID(Connection* con) {
    unique_ptr<PreparedStatement> pstmt;
    unique_ptr<ResultSet> res;

    pstmt.reset(con->prepareStatement(
        "SELECT PaymentID FROM payment ORDER BY PaymentID DESC LIMIT 1"
    ));

    res.reset(pstmt->executeQuery());

    if (res->next()) {
        string lastID = res->getString("PaymentID");  // e.g. P007
        int number = stoi(lastID.substr(1));          // 7
        number++;                                     // 8

        stringstream ss;
        ss << "P" << setw(3) << setfill('0') << number; // P008
        return ss.str();
    }

    // If no payment record exists yet
    return "P001";
}

void paymentAndInvoice(Connection* con, string resIDtoPay, string staffID) {
    string extraDesc;
    double extraAmount = 0.0;

    {
        unique_ptr<PreparedStatement> checkRes(
            con->prepareStatement(
                "SELECT ReservationID FROM reservation WHERE ReservationID = ?"
            )
        );
        checkRes->setString(1, resIDtoPay);
        unique_ptr<ResultSet> res(checkRes->executeQuery());

        if (!res->next()) {
            cout << "\033[1;31mInvalid input: Reservation ID not found.\033[0m\n";
            system("pause");
            return;
        }
    }

    // ===================== CHECK PAYMENT DUPLICATE =====================
    {
        unique_ptr<PreparedStatement> checkPay(
            con->prepareStatement(
                "SELECT PaymentID FROM payment WHERE ReservationID = ?"
            )
        );
        checkPay->setString(1, resIDtoPay);
        unique_ptr<ResultSet> resPay(checkPay->executeQuery());

        if (resPay->next()) {
            cout << "\033[1;31mInvalid input: Payment already completed for this reservation.\033[0m\n";
            system("pause");
            return;
        }
    }

    double totalAmount = generateBill(con, resIDtoPay, extraDesc, extraAmount);

    if (totalAmount <= 0)
        return;

    char confirm;
    cout << "\nProceed to payment? (Y/N): ";
    cin >> confirm;

    if (toupper(confirm) != 'Y') {
        cout << "Payment cancelled.\n";
        system("pause");
        return;
    }

    int payOption = 0;
    string paymentMethod;

    cout << "\n========== CHOOSE PAYMENT METHOD ==========\n";
    cout << "1. Debit Card / Credit Card\n";
    cout << "2. Bank Transfer\n";
    cout << "Enter choice: ";
    cin >> payOption;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    if (payOption == 1) {
        string cardNo, expDate;
        int cvv;

        cout << "\nChoose Card Type (Debit/Credit): ";
        getline(cin, paymentMethod);

        cout << "Enter card number: ";
        getline(cin, cardNo);

        cout << "Enter expiry date: ";
        getline(cin, expDate);

        cout << "Enter CVV: ";
        cin >> cvv;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        cout << "\nPayment is successful!\n";
    }
    else if (payOption == 2) {
        paymentMethod = "Bank Transfer";
        string payStatus;

        cout << "\nPlease transfer to this account.";
        cout << "\nBank name: Maybank";
        cout << "\nAccount No: 123456789";

        cout << "\nEnter DONE once verified: ";
        getline(cin, payStatus);

        if (payStatus == "DONE") {
            cout << "\nPayment is successful!\n";
        }
        else {
            cout << "\nPayment unsuccessful.\n";
            system("pause");
            return;
        }
    }
    else {
        cout << "\nInvalid payment option.\n";
        system("pause");
        return;
    }

    string paymentID = generatePaymentID(con);
    string paymentDate = setCurrentDate();

    unique_ptr<PreparedStatement> pstmt(
        con->prepareStatement(
            "INSERT INTO payment "
            "(PaymentID, ExtraChargesDescription, ExtraChargesAmount, "
            "TotalAmount, PaymentDate, PaymentMethod, ReservationID, StaffID) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?)"
        )
    );

    pstmt->setString(1, paymentID);
    pstmt->setString(2, extraDesc);
    pstmt->setDouble(3, extraAmount);
    pstmt->setDouble(4, totalAmount);
    pstmt->setString(5, paymentDate);
    pstmt->setString(6, paymentMethod);
    pstmt->setString(7, resIDtoPay);
    pstmt->setString(8, staffID);

    pstmt->executeUpdate();

    cout << "\nPayment recorded successfully!\n";

    printReceipt(con, resIDtoPay);

    system("pause");
}

void printReceipt(Connection* con, string resIDtoPay) {
    // ===================== FETCH RECEIPT DATA =====================
    unique_ptr<PreparedStatement> pstmt(
        con->prepareStatement(
            "SELECT "
            "p.PaymentID, "
            "p.ExtraChargesDescription, p.ExtraChargesAmount, "
            "p.TotalAmount, p.PaymentDate, p.PaymentMethod, p.StaffID, "
            "g.GuestID, g.FullName, "
            "r.TotalNights, r.RoomID, "
            "rm.RoomPrice "
            "FROM payment p "
            "JOIN reservation r ON p.ReservationID = r.ReservationID "
            "JOIN guest g ON r.GuestID = g.GuestID "
            "JOIN room rm ON r.RoomID = rm.RoomID "
            "WHERE p.ReservationID = ?"
        )
    );

    pstmt->setString(1, resIDtoPay);
    unique_ptr<ResultSet> res(pstmt->executeQuery());

    if (!res->next()) {
        cout << "\nPayment not found.\n";
        system("pause");
        return;
    }

    int totalNights = res->getInt("TotalNights");
    double roomPrice = res->getDouble("RoomPrice");


    // ===================== PRINT RECEIPT =====================
    cout << "\n============ RECEIPT ============\n";
    cout << "Payment ID      : " << res->getString("PaymentID") << endl;
    cout << "Payment Date    : " << res->getString("PaymentDate") << endl;
    cout << "Payment Method  : " << res->getString("PaymentMethod") << endl;
    cout << "Staff ID        : " << res->getString("StaffID") << endl;

    cout << "\nGuest ID        : " << res->getString("GuestID") << endl;
    cout << "Guest Name      : " << res->getString("FullName") << endl;
    cout << "Reservation ID  : " << resIDtoPay << endl;
    cout << "Room ID         : " << res->getString("RoomID") << endl;

    cout << "\nCharges Breakdown:\n";
    cout << "---------------------------------------\n";
    cout << fixed << setprecision(2);
    cout << "Room Price (RM) : " << roomPrice << endl;
    cout << "Total Nights    : " << totalNights << endl;
    cout << "Room Subtotal   : " << roomPrice * totalNights << endl;

    cout << "\nExtra Charges:\n";
    if (res->getDouble("ExtraChargesAmount") > 0) {
        cout << "- " << res->getString("ExtraChargesDescription") << " : RM " << res->getDouble("ExtraChargesAmount") << endl;
    }
    else {
        cout << "- None\n";
    }

    cout << "---------------------------------------\n";
    cout << "TOTAL AMOUNT    : RM " << res->getDouble("TotalAmount") << endl;

    cout << "---------------------------------------\n";
    cout << "Thank you for staying with us!\n";
    cout << "This is a system-generated receipt.\n";
    cout << "No signature required.\n";
    cout << "---------------------------------------\n";
}

string getMaskedPassword() {
    string password;
    char ch;

    while (true) {
        ch = _getch();

        if (ch == 13) {
            cout << endl;
            break;
        }
        else if (ch == 8) {
            if (!password.empty()) {
                password.pop_back();
                cout << "\b \b";
            }
        }
        else {
            password += ch;
            cout << "*";
        }
    }
    return password;
}

int main()
{
    try {
        sql::mysql::MySQL_Driver* driver;
        sql::Connection* con;

        driver = sql::mysql::get_mysql_driver_instance();
        con = driver->connect("tcp://localhost:3306", "root", "1234abc");
        con->setSchema("jiaxuandb");

        string loggedInStaffID;

        while (true) {
            cout << "\n-------------------------------------\n";
            cout << "      HOTEL MANAGEMENT SYSTEM     ";
            cout << "\n-------------------------------------\n";
            cout << "Select Role: \n";
            cout << "1. Admin\n";
            cout << "2. Staff\n";
            cout << "3. Exit Program\n";
            cout << "Enter Your Choice: ";

            int role;
            cin >> role;
            cin.ignore();

            if (role == 1) {
                system("cls");
                cout << "---ADMIN ACCESS---\n";
                string adminPassword;
                cout << "Enter admin access password: ";
                adminPassword = getMaskedPassword();

                if (adminPassword != "admin123") {
                    cout << "Access denied. Returning to main menu...\n";
                    continue;
                }

                while (true) {
                    system("cls");
                    cout << "\n---ADMIN MENU---\n";
                    cout << "1. Create User\n";
                    cout << "2. Generate Report\n";
                    cout << "3. Back to Main Menu\n";
                    cout << "Enter your choice: ";

                    int adminChoice;
                    cin >> adminChoice;
                    cin.ignore();

                    if (adminChoice == 1) {
                        system("cls");
                        createUser(con);
                    }
                    else if (adminChoice == 2) {
                        system("cls");
                        generateReport(con);
                    }
                    else if (adminChoice == 3) {
                        system("cls");
                        break;
                    }
                    else {
                        cout << "Invalid choice. Please try again.\n";
                    }
                }
            }
            else if (role == 2) {
                system("cls");
                if (staffLogin(con, loggedInStaffID)) {
                    staffMenu(con, loggedInStaffID);
                }
            }
            else if (role == 3) {
                cout << "Exiting program. Goodbye!\n";
            }
            else {
                cout << "Invalid choice. Please try again.\n";
            }
        }
        delete con;
    }
    catch (sql::SQLException& e) {
        cout << "\n=== CONNECTION FAILED ===\n";
        cout << "Error: " << e.what() << endl;
        cout << "MySQL Error Code: " << e.getErrorCode() << endl;
        cout << "SQLState: " << e.getSQLState() << endl;
    }

    return 0;
}