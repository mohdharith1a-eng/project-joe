// Main application entry point, handling Firebase initialization and app structure.

import 'dart:async';
import 'package:flutter/material.dart';
import 'package:firebase_core/firebase_core.dart';
import 'package:firebase_auth/firebase_auth.dart';
import 'firebase_options.dart';
import 'dashboard.dart';
import 'login.dart';


bool _isInitializing = false;
bool _isInitialized = false;
Completer<bool>? _initCompleter;

/// Initialize Firebase with aggressive error handling for ConcurrentModificationException
Future<bool> initializeFirebase() async {
  // Check if Firebase apps already exist - if so, we're done!
  if (Firebase.apps.isNotEmpty) {
    print("✅ Firebase already initialized (${Firebase.apps.length} app(s))");
    _isInitialized = true;
    return true;
  }
  

  if (_isInitializing && _initCompleter != null) {
    print("⏳ Waiting for existing initialization...");
    return _initCompleter!.future;
  }
  
  _isInitializing = true;
  _initCompleter = Completer<bool>();
  
  print("🚀 Attempting Firebase initialization...");
  

  await Future.delayed(const Duration(milliseconds: 800));
  

  if (Firebase.apps.isNotEmpty) {
    print("✅ Firebase initialized by another thread");
    _isInitialized = true;
    _isInitializing = false;
    _initCompleter!.complete(true);
    return true;
  }
  

  try {
    print("📝 Calling Firebase.initializeApp()...");
    await Firebase.initializeApp(
      options: DefaultFirebaseOptions.currentPlatform,
    );
    
    // Wait a moment and verify
    await Future.delayed(const Duration(milliseconds: 300));
    if (Firebase.apps.isNotEmpty) {
      print("✅ Firebase.initializeApp() completed successfully");
      _isInitialized = true;
      _isInitializing = false;
      _initCompleter!.complete(true);
      return true;
    } else {
      throw Exception("Firebase.initializeApp() returned but no apps found");
    }
  } catch (e) {
    String errorMsg = e.toString();
    print("⚠️ Exception during initializeApp(): $errorMsg");
    

    if (errorMsg.contains('ConcurrentModificationException') || 
        errorMsg.contains('ExecutionException')) {
      print("⏳ Checking if Firebase initialized despite exception...");
      

      for (int i = 0; i < 15; i++) {
        await Future.delayed(const Duration(milliseconds: 400));
        if (Firebase.apps.isNotEmpty) {
          print("✅ Firebase IS initialized! Ignoring the exception.");
          _isInitialized = true;
          _isInitializing = false;
          _initCompleter!.complete(true);
          return true;
        }
      }
      

      await Future.delayed(const Duration(milliseconds: 2000));
      if (Firebase.apps.isNotEmpty) {
        print("✅ Firebase initialized (late detection)!");
        _isInitialized = true;
        _isInitializing = false;
        _initCompleter!.complete(true);
        return true;
      }
      
      print("❌ Firebase not initialized after waiting");
    } else {

      print("⚠️ Non-concurrent error, but checking if Firebase works anyway...");
    }
  }
  

  await Future.delayed(const Duration(milliseconds: 500));
  if (Firebase.apps.isNotEmpty) {
    print("✅ Firebase is working! Proceeding...");
    _isInitialized = true;
    _isInitializing = false;
    _initCompleter!.complete(true);
    return true;
  }
  

  print("❌ Firebase initialization failed");
  _isInitializing = false;
  _initCompleter!.complete(false);
  return false;
}

void main() async {
  WidgetsFlutterBinding.ensureInitialized();
  

  await Future.delayed(const Duration(milliseconds: 500));
  
  bool initialized = false;
  
  try {
    initialized = await initializeFirebase();
  } catch (e, stackTrace) {
    print("❌ Exception in initializeFirebase(): $e");
    print("Stack trace: $stackTrace");
  }
  

  if (!initialized) {
    print("⏳ Final check for Firebase...");
    await Future.delayed(const Duration(milliseconds: 2000));
    if (Firebase.apps.isNotEmpty) {
      print("✅ Firebase is working! Starting app anyway.");
      initialized = true;
    }
  }
  

  if (initialized || Firebase.apps.isNotEmpty) {
    print("🎉 Firebase initialized! Starting app...");
    runApp(const MyApp());
  } else {
    print("❌ Cannot start app - Firebase not initialized");
    runApp(const InitializationErrorApp(
      error: "Firebase initialization failed.\n\nPlease:\n1. Stop the app completely\n2. Run: flutter clean\n3. Run: flutter pub get\n4. Restart the app",
    ));
  }
}

class InitializationErrorApp extends StatelessWidget {
  final String? error;
  const InitializationErrorApp({super.key, this.error});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      home: Scaffold(
        body: Center(
          child: Padding(
            padding: const EdgeInsets.all(16.0),
            child: Column(
              mainAxisAlignment: MainAxisAlignment.center,
              children: [
                const Icon(Icons.error_outline, size: 64, color: Colors.red),
                const SizedBox(height: 16),
                const Text(
                  'Error: Could not initialize Firebase.',
                  style: TextStyle(fontSize: 18, fontWeight: FontWeight.bold),
                  textAlign: TextAlign.center,
                ),
                const SizedBox(height: 8),
                const Text(
                  'Check your configuration.',
                  style: TextStyle(fontSize: 14),
                  textAlign: TextAlign.center,
                ),
                if (error != null) ...[
                  const SizedBox(height: 16),
                  Text(
                    'Details: $error',
                    style: const TextStyle(fontSize: 12, color: Colors.grey),
                    textAlign: TextAlign.center,
                  ),
                ],
              ],
            ),
          ),
        ),
      ),
    );
  }
}

class MyApp extends StatelessWidget {
  const MyApp({super.key});

  @override
  Widget build(BuildContext context) {

    if (Firebase.apps.isEmpty) {
      return MaterialApp(
        title: 'Smart Warehouse Monitor',
        debugShowCheckedModeBanner: false,
        home: Scaffold(
          body: Center(
            child: Column(
              mainAxisAlignment: MainAxisAlignment.center,
              children: [
                const CircularProgressIndicator(),
                const SizedBox(height: 16),
                const Text('Initializing Firebase...'),
                const SizedBox(height: 32),
                ElevatedButton(
                  onPressed: () {

                    initializeFirebase().then((success) {
                      if (success) {

                        runApp(const MyApp());
                      }
                    });
                  },
                  child: const Text('Retry Firebase Initialization'),
                ),
              ],
            ),
          ),
        ),
      );
    }

    return MaterialApp(
      title: 'Smart Warehouse Monitor',
      debugShowCheckedModeBanner: false,
      theme: ThemeData(
        colorScheme: ColorScheme.fromSeed(seedColor: Colors.blue.shade800),
        useMaterial3: true,
        fontFamily: 'Inter',
      ),
      home: const AuthWrapper(), // Check authentication state
    );
  }
}

// ===================== AUTH WRAPPER =====================
// This widget checks if user is logged in and routes accordingly
class AuthWrapper extends StatelessWidget {
  const AuthWrapper({super.key});

  @override
  Widget build(BuildContext context) {
    return StreamBuilder<User?>(
      stream: FirebaseAuth.instance.authStateChanges(),
      builder: (context, snapshot) {

        if (snapshot.connectionState == ConnectionState.waiting) {
          return const Scaffold(
            body: Center(
              child: CircularProgressIndicator(),
            ),
          );
        }


        if (snapshot.hasData && snapshot.data != null) {
          return const DashboardScreen();
        }


        return const LoginScreen();
      },
    );
  }
}