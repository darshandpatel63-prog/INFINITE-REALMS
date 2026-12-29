import 'package:flutter_test/flutter_test.dart';
import 'package:infinite_realms_dashboard/main.dart';

void main() {
  testWidgets('Dashboard shell renders title and notice', (WidgetTester tester) async {
    await tester.pumpWidget(const DashboardApp());
    expect(find.text('INFINITE REALMS — Dashboard'), findsOneWidget);
    expect(find.textContaining('No game rules'), findsOneWidget);
  });
}
