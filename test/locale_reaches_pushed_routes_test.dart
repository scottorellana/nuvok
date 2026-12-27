import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:nuvok/app.dart';
import 'package:nuvok/core/locale_service.dart';
import 'package:nuvok/core/nuvok_library.dart';

/// Lo que se abre encima de la pantalla principal (árbol de decisión,
/// metrónomo, confirmación del SOS, hoja «Más») salía siempre en español: el
/// proveedor de idioma estaba dentro de `home` y las rutas nuevas quedaban
/// fuera. Se prueba con la app REAL, porque montar cada pantalla con su propio
/// proveedor es justo lo que escondía el fallo.
void main() {
  TestWidgetsFlutterBinding.ensureInitialized();

  setUp(() async => NuvokLibrary.init());
  tearDown(() => LocaleService.instance.setLanguage(AppLanguage.es));

  Widget probe() => Builder(
      builder: (c) => Material(child: Text('probe:${tr(c, 'emergency')}')));

  Future<BuildContext> openApp(WidgetTester tester, AppLanguage lang) async {
    LocaleService.instance.setLanguage(lang);
    await tester.pumpWidget(const NuvokApp(firstRun: false));
    await tester.pump(const Duration(milliseconds: 100));
    return tester.element(find.byType(HomeShell));
  }

  Future<void> closeApp(WidgetTester tester) async {
    await tester.pumpWidget(const SizedBox());
    await tester.pump(const Duration(minutes: 1));
  }

  for (final lang in [AppLanguage.en, AppLanguage.fr, AppLanguage.ht]) {
    final expected = 'probe:${AppStrings(lang).t('emergency')}';

    testWidgets('una pantalla nueva sale en ${lang.code}', (tester) async {
      final context = await openApp(tester, lang);
      Navigator.of(context)
          .push(MaterialPageRoute<void>(builder: (_) => probe()));
      await tester.pump();
      await tester.pump(const Duration(seconds: 1));
      expect(find.text(expected), findsOneWidget);
      await closeApp(tester);
    });

    testWidgets('un diálogo y una hoja salen en ${lang.code}', (tester) async {
      final context = await openApp(tester, lang);
      showDialog<void>(context: context, builder: (_) => probe());
      await tester.pump();
      await tester.pump(const Duration(seconds: 1));
      expect(find.text(expected), findsOneWidget);
      Navigator.of(context, rootNavigator: true).pop();
      await tester.pump(const Duration(seconds: 1));

      showModalBottomSheet<void>(context: context, builder: (_) => probe());
      await tester.pump();
      await tester.pump(const Duration(seconds: 1));
      expect(find.text(expected), findsOneWidget);
      await closeApp(tester);
    });
  }
}
