# Hotel-Management-System
A comprehensive console-based Hotel Management System developed in C++ with MySQL database integration. This system automates core hotel operations including room booking, guest management, billing, payment processing, and report generation, replacing manual processes with an efficient digital solution.

# Features of Core Modules
1. Staff Management
Secure staff registration and authentication
Role-based access control (Admin & Staff)
Login/Logout functionality

2. Room Management
Add, view, update, delete, and search room records
Room categorization with base pricing
Real-time room availability tracking
Automatic status updates on check-in/check-out

3. Guest Management
Complete guest profile management
CRUD operations for guest records
Guest history tracking

4. Reservation Management
Create and manage bookings
Automatic double-booking prevention
Reservation status tracking (Pending, Checked-In, Completed, Cancelled)
View booking history

5. Billing & Payment
Automated bill calculation (room charges + additional services + taxes)
Multiple payment methods support (Card, Bank Transfer)
Digital receipt generation
Payment transaction tracking

6. Report Generation
Room occupancy by month
Room occupancy by category
Revenue by month

# Technical Stack
Language: C++
Database: MySQL
Interface: Console-based (text interface)
Architecture: Stand-alone local execution

# Prerequisites
Before running the system, ensure you have:
C++ Compiler (GCC, Visual Studio, or any C++ compiler)
MySQL Server installed and running
MySQL Connector/C++ (for database connectivity)

# User Roles
1. Administrator
Staff management (create, update, delete staff accounts)
View reports
System oversight

3. Hotel Staff
Guest management
Room management
Reservation handling
Billing and payment processing

# Business Rules Implemented
Only administrators can manage staff records
Rooms can only be reserved if marked available
Double-booking prevention for overlapping dates
Automatic bill generation for completed stays
Real-time room availability updates
Valid payments only for valid reservations
