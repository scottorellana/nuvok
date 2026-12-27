import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:nuvok/core/locale_service.dart';
import 'package:nuvok/modules/emergency/emergency_page.dart';
import 'package:nuvok/modules/emergency/medical_diagrams.dart';

/// Quien no sabe RCP copia lo que se mueve en la pantalla: la animación tiene
/// que ir al ritmo que dice la guía, y no salir donde enseña otra técnica.
void main() {
  TestWidgetsFlutterBinding.ensureInitialized();

  testWidgets('la animación comprime entre 100 y 120 veces por minuto',
      (tester) async {
    await tester.pumpWidget(
        const MaterialApp(home: Scaffold(body: CprAnimation())));
    AnimationController ctrl() => (tester
        .widgetList<AnimatedBuilder>(find.descendant(
            of: find.byType(CprAnimation),
            matching: find.byType(AnimatedBuilder)))
        .first
        .animation as AnimationController);
    var compressions = 0;
    var down = false;
    for (var ms = 0; ms < 60000; ms += 10) {
      await tester.pump(const Duration(milliseconds: 10));
      if (ctrl().value > 0.8 && !down) {
        compressions++;
        down = true;
      } else if (ctrl().value < 0.2) {
        down = false;
      }
    }
    expect(compressions, inInclusiveRange(100, 120));
  });

  testWidgets('el rótulo da la profundidad de adulto y no cambia',
      (tester) async {
    await tester.pumpWidget(
        const MaterialApp(home: Scaffold(body: CprAnimation())));
    for (var i = 0; i < 10; i++) {
      expect(find.textContaining('5–6 cm'), findsOneWidget);
      await tester.pump(const Duration(milliseconds: 90));
    }
  });

  test('las cifras del rótulo son las mismas en los 7 idiomas', () {
    for (final lang in AppLanguage.values) {
      final text = AppStrings(lang).t('cprAdultDepthRate');
      expect(text, contains('5–6'), reason: '$lang');
      expect(text, contains('100–120'), reason: '$lang');
    }
  });

  Future<void> openGuide(WidgetTester tester, String query, String title) async {
    tester.view.physicalSize = const Size(1000, 6000);
    tester.view.devicePixelRatio = 1;
    addTearDown(tester.view.reset);
    await tester.pumpWidget(const MaterialApp(home: EmergencyPage()));
    await tester.pumpAndSettle();
    await tester.enterText(find.byType(TextField).first, query);
    await tester.pumpAndSettle();
    await tester.tap(find.textContaining(title).first);
    for (var i = 0; i < 6; i++) {
      await tester.pump(const Duration(milliseconds: 120));
    }
    expect(find.byType(CriticalStepsCard), findsOneWidget);
  }

  testWidgets('la guía de adulto enseña la animación', (tester) async {
    await openGuide(tester, 'rcp', 'RCP en adultos');
    expect(find.byType(CprAnimation), findsOneWidget);
  });

  testWidgets('la guía de niños y lactantes no enseña la técnica de adulto',
      (tester) async {
    await openGuide(tester, 'lactante', 'RCP en niños y lactantes');
    expect(find.byType(CprAnimation), findsNothing);
    // La ilustración que sí enseña la técnica va con su explicación a la vista.
    expect(
        find.textContaining('dedos detrás de la espalda'), findsOneWidget);
  });
}
