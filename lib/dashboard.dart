import 'package:flutter/material.dart';
import 'package:firebase_core/firebase_core.dart';
import 'package:firebase_auth/firebase_auth.dart';
import 'package:firebase_database/firebase_database.dart';
import 'package:font_awesome_flutter/font_awesome_flutter.dart';
import 'login.dart';

class DashboardScreen extends StatelessWidget {
  const DashboardScreen({super.key});

  void _showLogoutDialog(BuildContext context) {
    showDialog(
      context: context,
      builder: (BuildContext context) {
        return AlertDialog(
          title: const Text('Logout'),
          content: const Text('Are you sure you want to logout?'),
          actions: [
            TextButton(
              onPressed: () => Navigator.of(context).pop(),
              child: const Text('Cancel'),
            ),
            TextButton(
              onPressed: () async {
                await FirebaseAuth.instance.signOut();
                if (context.mounted) {
                  Navigator.of(context).pushAndRemoveUntil(
                    MaterialPageRoute(builder: (context) => const LoginScreen()),
                    (route) => false,
                  );
                }
              },
              child: const Text('Logout', style: TextStyle(color: Colors.red)),
            ),
          ],
        );
      },
    );
  }

  void _showUserProfile(BuildContext context, User? user) {
    showDialog(
      context: context,
      builder: (BuildContext context) {
        return AlertDialog(
          title: const Text('User Profile'),
          content: Column(
            mainAxisSize: MainAxisSize.min,
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              if (user?.displayName != null) ...[
                const Text('Name:', style: TextStyle(fontWeight: FontWeight.bold)),
                Text(user!.displayName!),
                const SizedBox(height: 12),
              ],
              const Text('Email:', style: TextStyle(fontWeight: FontWeight.bold)),
              Text(user?.email ?? 'N/A'),
              if (user?.emailVerified == false) ...[
                const SizedBox(height: 8),
                const Text(
                  'Email not verified',
                  style: TextStyle(color: Colors.orange, fontSize: 12),
                ),
              ],
            ],
          ),
          actions: [
            TextButton(
              onPressed: () => Navigator.of(context).pop(),
              child: const Text('Close'),
            ),
          ],
        );
      },
    );
  }

  @override
  Widget build(BuildContext context) {
    // Check if Firebase is initialized
    if (Firebase.apps.isEmpty) {
      return Scaffold(
        appBar: AppBar(
          title: const Text(
            'Warehouse Realtime Dashboard',
            style: TextStyle(fontWeight: FontWeight.bold, color: Colors.white),
          ),
          backgroundColor: Colors.blue.shade800,
          centerTitle: true,
        ),
        body: const Center(
          child: Padding(
            padding: EdgeInsets.all(16.0),
            child: Column(
              mainAxisAlignment: MainAxisAlignment.center,
              children: [
                Icon(Icons.error_outline, size: 64, color: Colors.red),
                SizedBox(height: 16),
                Text(
                  'Firebase Not Initialized',
                  style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
                  textAlign: TextAlign.center,
                ),
                SizedBox(height: 8),
                Text(
                  'Please restart the app.',
                  style: TextStyle(fontSize: 14),
                  textAlign: TextAlign.center,
                ),
              ],
            ),
          ),
        ),
      );
    }

    final user = FirebaseAuth.instance.currentUser;

    return Scaffold(
      appBar: AppBar(
        title: const Text(
          'Warehouse Realtime Dashboard',
          style: TextStyle(fontWeight: FontWeight.bold, color: Colors.white),
        ),
        backgroundColor: Colors.blue.shade800,
        centerTitle: true,
        actions: [
          // User info and logout
          PopupMenuButton<String>(
            icon: const Icon(Icons.account_circle, color: Colors.white),
            onSelected: (value) {
              if (value == 'logout') {
                _showLogoutDialog(context);
              } else if (value == 'profile') {
                _showUserProfile(context, user);
              }
            },
            itemBuilder: (BuildContext context) => [
              PopupMenuItem(
                value: 'profile',
                child: Row(
                  children: [
                    const Icon(Icons.person, size: 20),
                    const SizedBox(width: 8),
                    Text(user?.displayName ?? user?.email ?? 'User'),
                  ],
                ),
              ),
              const PopupMenuItem(
                value: 'logout',
                child: Row(
                  children: [
                    Icon(Icons.logout, size: 20, color: Colors.red),
                    SizedBox(width: 8),
                    Text('Logout', style: TextStyle(color: Colors.red)),
                  ],
                ),
              ),
            ],
          ),
        ],
      ),
      body: const SingleChildScrollView(
        padding: EdgeInsets.all(16.0),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            SystemStatusCard(),
            SizedBox(height: 24),
            ModeSwitchCard(),
            SizedBox(height: 24),
            Text(
              "Sensor Readings",
              style: TextStyle(fontSize: 20, fontWeight: FontWeight.bold, color: Colors.black87),
            ),
            SizedBox(height: 16),
            SensorDataGrid(),
            SizedBox(height: 24),
            Text(
              "Manual Control",
              style: TextStyle(fontSize: 20, fontWeight: FontWeight.bold, color: Colors.black87),
            ),
            SizedBox(height: 16),
            ManualControlSection(),
            SizedBox(height: 24),
            Text(
              "Actuator Status (Reported by ESP32)",
              style: TextStyle(fontSize: 20, fontWeight: FontWeight.bold, color: Colors.black87),
            ),
            SizedBox(height: 16),
            ActuatorStatusGrid(),
          ],
        ),
      ),
    );
  }
}

// ===================== MODE SWITCH =====================

class ModeSwitchCard extends StatefulWidget {
  const ModeSwitchCard({super.key});

  @override
  State<ModeSwitchCard> createState() => _ModeSwitchCardState();
}

class _ModeSwitchCardState extends State<ModeSwitchCard> {
  bool _isUpdating = false;

  Future<void> _toggleMode(bool newValue) async {
    if (_isUpdating) return;
    
    setState(() {
      _isUpdating = true;
    });

    try {
      final ref = FirebaseDatabase.instance.ref("ManualControl/Mode");
      
      print("🔄 Toggling Manual Mode:");
      print("   New Value: $newValue");
      
      // Write to Firebase
      await ref.set(newValue);
      print("✅ Written to ManualControl/Mode: $newValue");
      
      // Verify the write
      await Future.delayed(const Duration(milliseconds: 300));
      final verifySnap = await ref.get();
      final verifiedValue = verifySnap.value as bool?;
      print("🔍 Verification: $verifiedValue (expected: $newValue)");
      
      if (verifiedValue == newValue) {
        print("✅ Manual Mode update confirmed!");
        if (mounted) {
          ScaffoldMessenger.of(context).showSnackBar(
            SnackBar(
              content: Text("Mode: ${newValue ? 'MANUAL' : 'AUTO'}"),
              duration: const Duration(seconds: 1),
              backgroundColor: newValue ? Colors.red : Colors.green,
            ),
          );
        }
      } else {
        print("⚠️ Verification mismatch!");
      }
      
      print("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    } catch (e) {
      print("❌ Error toggling Manual Mode: $e");
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(
            content: Text("Error: ${e.toString()}"),
            duration: const Duration(seconds: 3),
            backgroundColor: Colors.red,
          ),
        );
      }
    } finally {
      if (mounted) {
        setState(() {
          _isUpdating = false;
        });
      }
    }
  }

  @override
  Widget build(BuildContext context) {
    final ref = FirebaseDatabase.instance.ref("ManualControl/Mode");

    return StreamBuilder(
      stream: ref.onValue,
      builder: (context, snapshot) {
        bool isManual = false;
        bool hasError = false;
        
        if (snapshot.hasError) {
          hasError = true;
          print("Error reading ManualControl/Mode: ${snapshot.error}");
        } else if (snapshot.hasData && snapshot.data!.snapshot.value != null) {
          try {
            isManual = snapshot.data!.snapshot.value as bool;
          } catch (e) {
            print("Error parsing ManualControl/Mode: $e");
            hasError = true;
          }
        }

        return Container(
          padding: const EdgeInsets.all(16),
          decoration: BoxDecoration(
            color: Colors.white,
            borderRadius: BorderRadius.circular(15),
            border: Border.all(
              color: hasError ? Colors.red : Colors.grey.shade300,
              width: hasError ? 2 : 1,
            ),
          ),
          child: Row(
            mainAxisAlignment: MainAxisAlignment.spaceBetween,
            children: [
              const Text(
                "System Mode",
                style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
              ),
              Row(
                children: [
                  Text(
                    isManual ? "MANUAL" : "AUTO",
                    style: TextStyle(
                      fontSize: 16,
                      fontWeight: FontWeight.bold,
                      color: isManual ? Colors.red : Colors.green,
                    ),
                  ),
                  const SizedBox(width: 10),
                  Switch(
                    value: isManual,
                    activeColor: Colors.red,
                    onChanged: _isUpdating ? null : (value) {
                      _toggleMode(value);
                    },
                  ),
                  if (_isUpdating)
                    const SizedBox(
                      width: 16,
                      height: 16,
                      child: CircularProgressIndicator(strokeWidth: 2),
                    ),
                ],
              ),
            ],
          ),
        );
      },
    );
  }
}

// ===================== SYSTEM STATUS =====================

class SystemStatusCard extends StatelessWidget {
  const SystemStatusCard({super.key});

  @override
  Widget build(BuildContext context) {
    final statusRef = FirebaseDatabase.instance.ref('SensorData/SystemStatus');

    return StreamBuilder(
      stream: statusRef.onValue,
      builder: (context, snapshot) {
        String status = 'Awaiting Data...';
        Color color = Colors.grey.shade600;

        if (snapshot.hasData && snapshot.data!.snapshot.value != null) {
          status = snapshot.data!.snapshot.value.toString();
          if (status.contains('ALERT')) color = Colors.red.shade700;
          else if (status == 'SAFE') color = Colors.green.shade700;
        }

        return Container(
          width: double.infinity,
          padding: const EdgeInsets.symmetric(horizontal: 20, vertical: 15),
          decoration: BoxDecoration(
            color: color,
            borderRadius: BorderRadius.circular(15.0),
            boxShadow: [
              BoxShadow(
                color: color.withOpacity(0.4),
                blurRadius: 10,
                offset: const Offset(0, 5),
              ),
            ],
          ),
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              const Text(
                'SYSTEM STATUS',
                style: TextStyle(color: Colors.white70, fontSize: 14, fontWeight: FontWeight.w600),
              ),
              const SizedBox(height: 5),
              Text(
                status,
                style: const TextStyle(color: Colors.white, fontSize: 30, fontWeight: FontWeight.w900),
              ),
            ],
          ),
        );
      },
    );
  }
}

// ===================== SENSOR GRID =====================

class SensorDataGrid extends StatelessWidget {
  const SensorDataGrid({super.key});

  @override
  Widget build(BuildContext context) {
    return GridView.count(
      shrinkWrap: true,
      physics: const NeverScrollableScrollPhysics(),
      crossAxisCount: 2,
      crossAxisSpacing: 16.0,
      mainAxisSpacing: 16.0,
      childAspectRatio: 1.2,
      children: const [
        SensorCard(path: 'SensorData/Temperature', title: 'Temperature', unit: '°C', icon: FontAwesomeIcons.temperatureThreeQuarters, isCritical: true, threshold: 30.0),
        SensorCard(path: 'SensorData/Humidity', title: 'Humidity', unit: '%', icon: FontAwesomeIcons.cloudRain),
        SensorCard(path: 'SensorData/GasLevel', title: 'Gas Level', unit: 'PPM', icon: FontAwesomeIcons.smog, isCritical: true, threshold: 500.0),
        SensorCard(path: 'SensorData/Distance', title: 'Distance', unit: 'cm', icon: FontAwesomeIcons.ruler, isCritical: true, threshold: 10.0, isLowCritical: true),
      ],
    );
  }
}

// ===================== SENSOR CARD =====================

class SensorCard extends StatelessWidget {
  final String path;
  final String title;
  final String unit;
  final IconData icon;
  final bool isCritical;
  final double? threshold;
  final bool isLowCritical;

  const SensorCard({super.key, required this.path, required this.title, required this.unit, required this.icon, this.isCritical = false, this.threshold, this.isLowCritical = false});

  @override
  Widget build(BuildContext context) {
    final ref = FirebaseDatabase.instance.ref(path);

    return StreamBuilder(
      stream: ref.onValue,
      builder: (context, snapshot) {
        String displayValue = '---';
        double? numericValue;
        Color displayColor = Colors.blue.shade600;

        if (snapshot.hasData && snapshot.data!.snapshot.value != null) {
          final v = snapshot.data!.snapshot.value;
          if (v is int) { numericValue = v.toDouble(); displayValue = v.toString(); }
          else if (v is double) { numericValue = v; displayValue = v.toStringAsFixed(1); }
        }

        bool inAlert = false;
        if (isCritical && numericValue != null && threshold != null) {
          inAlert = isLowCritical ? (numericValue > 0 && numericValue <= threshold!) : (numericValue > threshold!);
        }

        if (inAlert) displayColor = Colors.red.shade700;
        else if (numericValue != null) displayColor = Colors.green.shade700;

        return Container(
          padding: const EdgeInsets.all(16),
          decoration: BoxDecoration(
            color: Colors.white,
            borderRadius: BorderRadius.circular(15),
            border: Border.all(color: inAlert ? Colors.red : Colors.grey.shade300),
          ),
          child: Column(
            mainAxisAlignment: MainAxisAlignment.spaceBetween,
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              Row(
                mainAxisAlignment: MainAxisAlignment.spaceBetween,
                children: [
                  FaIcon(icon, color: displayColor, size: 26),
                  if (inAlert)
                    const Text("ALERT", style: TextStyle(color: Colors.red, fontWeight: FontWeight.bold)),
                ],
              ),
              Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text(title, style: const TextStyle(fontSize: 14, fontWeight: FontWeight.w600)),
                  const SizedBox(height: 4),
                  Row(
                    crossAxisAlignment: CrossAxisAlignment.baseline,
                    textBaseline: TextBaseline.alphabetic,
                    children: [
                      Text(displayValue, style: const TextStyle(fontSize: 28, fontWeight: FontWeight.bold, color: Colors.black87)),
                      const SizedBox(width: 4),
                      Text(unit, style: const TextStyle(fontSize: 16, color: Colors.grey)),
                    ],
                  ),
                ],
              ),
            ],
          ),
        );
      },
    );
  }
}

// ===================== MANUAL CONTROL SECTION =====================

class ManualControlSection extends StatelessWidget {
  const ManualControlSection({super.key});

  @override
  Widget build(BuildContext context) {
    return GridView.count(
      shrinkWrap: true,
      physics: const NeverScrollableScrollPhysics(),
      crossAxisCount: 2,
      crossAxisSpacing: 16,
      mainAxisSpacing: 16,
      childAspectRatio: 1.5,
      children: [
        ManualControlCard(path: "ManualControl/LED", title: "Relay LED", icon: FontAwesomeIcons.lightbulb),
        ManualControlCard(path: "ManualControl/Servo", title: "Relay Servo", icon: FontAwesomeIcons.gear),
      ],
    );
  }
}

// ===================== MANUAL CONTROL CARD =====================

class ManualControlCard extends StatefulWidget {
  final String path;
  final String title;
  final IconData icon;

  const ManualControlCard({super.key, required this.path, required this.title, required this.icon});

  @override
  State<ManualControlCard> createState() => _ManualControlCardState();
}

class _ManualControlCardState extends State<ManualControlCard> {
  bool _isLoading = false;

  Future<void> _toggleRelay(bool currentValue) async {
    try {
      setState(() {
        _isLoading = true;
      });

      final ref = FirebaseDatabase.instance.ref(widget.path);
      final modeRef = FirebaseDatabase.instance.ref("ManualControl/Mode");

      // Check if manual mode is enabled
      final modeSnap = await modeRef.get();
      bool isManual = modeSnap.value as bool? ?? false;

      if (!isManual) {
        if (mounted) {
          ScaffoldMessenger.of(context).showSnackBar(
            const SnackBar(
              content: Text("Enable MANUAL mode first!"),
              duration: Duration(seconds: 2),
              backgroundColor: Colors.orange,
            ),
          );
        }
        setState(() {
          _isLoading = false;
        });
        return;
      }

      // Toggle the relay value
      final newValue = !currentValue;
      
      print("🔄 Writing to Firebase:");
      print("   Path: ${widget.path}");
      print("   Value: $newValue");
      
      // Write to Firebase - primary path
      await ref.set(newValue);
      print("✅ Written to ${widget.path}");
      
      // Also write to RelayLED/RelayServo paths for compatibility
      if (widget.path == "ManualControl/LED") {
        try {
          await FirebaseDatabase.instance.ref("ManualControl/RelayLED").set(newValue);
          print("✅ Also wrote to ManualControl/RelayLED");
        } catch (e) {
          print("⚠️ Could not write to RelayLED: $e");
        }
      } else if (widget.path == "ManualControl/Servo") {
        try {
          await FirebaseDatabase.instance.ref("ManualControl/RelayServo").set(newValue);
          print("✅ Also wrote to ManualControl/RelayServo");
        } catch (e) {
          print("⚠️ Could not write to RelayServo: $e");
        }
      }

      // Verify the write by reading it back
      await Future.delayed(const Duration(milliseconds: 200));
      final verifySnap = await ref.get();
      final verifiedValue = verifySnap.value as bool?;
      print("🔍 Verification read: $verifiedValue (expected: $newValue)");

      // Show success message
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(
            content: Text("${widget.title} ${newValue ? 'ON' : 'OFF'} - Sent to Firebase"),
            duration: const Duration(seconds: 2),
            backgroundColor: Colors.green,
          ),
        );
      }

      print("📡 Firebase write completed - ESP32 should receive this value");
      print("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    } catch (e, stackTrace) {
      print("❌ Error toggling ${widget.title}: $e");
      print("Stack trace: $stackTrace");
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(
            content: Text("Error: ${e.toString()}"),
            duration: const Duration(seconds: 3),
            backgroundColor: Colors.red,
          ),
        );
      }
    } finally {
      if (mounted) {
        setState(() {
          _isLoading = false;
        });
      }
    }
  }

  @override
  Widget build(BuildContext context) {
    final ref = FirebaseDatabase.instance.ref(widget.path);

    return StreamBuilder(
      stream: ref.onValue,
      builder: (context, snapshot) {
        bool value = false;
        bool hasError = false;
        
        if (snapshot.hasError) {
          hasError = true;
          print("Error reading ${widget.path}: ${snapshot.error}");
        } else if (snapshot.hasData && snapshot.data!.snapshot.value != null) {
          try {
            value = snapshot.data!.snapshot.value as bool;
          } catch (e) {
            print("Error parsing value for ${widget.path}: $e");
            hasError = true;
          }
        }

        return Container(
          padding: const EdgeInsets.all(16),
          decoration: BoxDecoration(
            color: Colors.white,
            borderRadius: BorderRadius.circular(15),
            border: Border.all(
              color: hasError ? Colors.red : Colors.grey.shade300,
              width: hasError ? 2 : 1,
            ),
          ),
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              FaIcon(
                widget.icon,
                size: 26,
                color: hasError
                    ? Colors.grey
                    : (value ? Colors.red : Colors.green),
              ),
              const SizedBox(height: 8),
              Text(
                widget.title,
                style: const TextStyle(fontWeight: FontWeight.bold, fontSize: 16),
              ),
              if (hasError) ...[
                const SizedBox(height: 4),
                Text(
                  "Connection Error",
                  style: TextStyle(
                    fontSize: 12,
                    color: Colors.red.shade700,
                  ),
                ),
              ],
              const Spacer(),
              ElevatedButton(
                onPressed: _isLoading ? null : () => _toggleRelay(value),
                style: ElevatedButton.styleFrom(
                  backgroundColor: _isLoading
                      ? Colors.grey
                      : (value ? Colors.red : Colors.green),
                  foregroundColor: Colors.white,
                  minimumSize: const Size(double.infinity, 45),
                  disabledBackgroundColor: Colors.grey.shade400,
                ),
                child: _isLoading
                    ? const SizedBox(
                        height: 20,
                        width: 20,
                        child: CircularProgressIndicator(
                          strokeWidth: 2,
                          valueColor: AlwaysStoppedAnimation<Color>(Colors.white),
                        ),
                      )
                    : Text(value ? "TURN OFF" : "TURN ON"),
              ),
            ],
          ),
        );
      },
    );
  }
}

// ===================== ACTUATOR GRID =====================

class ActuatorStatusGrid extends StatelessWidget {
  const ActuatorStatusGrid({super.key});

  @override
  Widget build(BuildContext context) {
    return GridView.count(
      shrinkWrap: true,
      physics: const NeverScrollableScrollPhysics(),
      crossAxisCount: 2,
      crossAxisSpacing: 16,
      mainAxisSpacing: 16,
      childAspectRatio: 1.5,
      children: const [
        ActuatorCard(path: "ActuatorStatus/Servo", title: "Servo Gate", icon: FontAwesomeIcons.doorOpen),
        ActuatorCard(path: "ActuatorStatus/LED", title: "Warning Light", icon: FontAwesomeIcons.lightbulb),
      ],
    );
  }
}

// ===================== ACTUATOR CARD =====================

class ActuatorCard extends StatelessWidget {
  final String path;
  final String title;
  final IconData icon;

  const ActuatorCard({super.key, required this.path, required this.title, required this.icon});

  @override
  Widget build(BuildContext context) {
    final ref = FirebaseDatabase.instance.ref(path);

    return StreamBuilder(
      stream: ref.onValue,
      builder: (context, snapshot) {
        String text = "Unknown";
        Color color = Colors.grey.shade600;

        if (snapshot.hasData && snapshot.data!.snapshot.value != null) {
          text = snapshot.data!.snapshot.value.toString();
          if (text.contains("ON") || text.contains("OPEN")) color = Colors.blue.shade800;
          else color = Colors.green.shade700;
        }

        return Container(
          padding: const EdgeInsets.all(16),
          decoration: BoxDecoration(
            color: Colors.white,
            borderRadius: BorderRadius.circular(15),
            border: Border.all(color: Colors.grey.shade300),
          ),
          child: Column(
            mainAxisAlignment: MainAxisAlignment.spaceBetween,
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              FaIcon(icon, size: 26, color: color),
              Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text(title, style: const TextStyle(fontSize: 16, fontWeight: FontWeight.bold)),
                  const SizedBox(height: 4),
                  Text(text, style: TextStyle(fontSize: 14, color: color)),
                ],
              ),
            ],
          ),
        );
      },
    );
  }
}
