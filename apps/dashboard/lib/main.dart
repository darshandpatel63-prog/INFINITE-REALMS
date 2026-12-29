import 'package:flutter/material.dart';

/// Minimal Phase 0 Task 0.10 companion dashboard shell.
/// Real creator/admin workflows are deferred to Phase 9 (server-authorized only).
void main() {
  runApp(const DashboardApp());
}

class DashboardApp extends StatelessWidget {
  const DashboardApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'INFINITE REALMS Dashboard',
      theme: ThemeData.dark(useMaterial3: true),
      home: const DashboardHome(),
    );
  }
}

class DashboardHome extends StatelessWidget {
  const DashboardHome({super.key});

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(title: const Text('INFINITE REALMS — Dashboard')),
      body: const Center(
        child: Text(
          'Companion dashboard shell (Phase 0 Task 0.10).\n'
          'No game rules or client-side Creator privileges live here.',
          textAlign: TextAlign.center,
        ),
      ),
    );
  }
}
