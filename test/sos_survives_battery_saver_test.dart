import 'dart:async';
import 'dart:io';
import 'dart:typed_data';

import 'package:flutter/services.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:nuvok/core/nuvok_library.dart';
import 'package:nuvok/modules/maps/location_service.dart';
import 'package:nuvok/modules/mesh/mesh_envelope.dart';
import 'package:nuvok/modules/mesh/mesh_identity.dart';
import 'package:nuvok/modules/mesh/mesh_power_controller.dart';
import 'package:nuvok/modules/mesh/mesh_service.dart';
import 'package:nuvok/modules/mesh/mesh_transport.dart';
import 'package:nuvok/modules/tools/battery_policy.dart';
import 'package:nuvok/modules/tools/battery_saver.dart';

/// Alguien pide auxilio y su batería baja al 8 %. El ahorro automático apagaba
/// la malla entera, y con ella el SOS: dejaba de emitir justo cuando más falta
/// hacía, sin avisar.
class _FakeTransport implements MeshTransport {
  final _out = <Uint8List>[];
  final _ctrl = StreamController<Uint8List>.broadcast();

  int get sosSent => _out
      .map(MeshEnvelope.decode)
      .whereType<MeshEnvelope>()
      .where((e) => e.type == MeshType.sos)
      .length;

  @override
  String get name => 'fake';
  bool get available => true;
  @override
  Stream<Uint8List> get onData => _ctrl.stream;
  @override
  Future<void> start() async {}
  @override
  Future<void> stop() async {}
  @override
  Future<void> send(Uint8List data) async => _out.add(data);
}

void main() {
  TestWidgetsFlutterBinding.ensureInitialized();
  final messenger =
      TestDefaultBinaryMessengerBinding.instance.defaultBinaryMessenger;

  late Directory tmp;
  late _FakeTransport transport;
  late MeshService mesh;
  final saver = BatterySaverController.instance;
  final radioModes = <String>[];

  setUp(() async {
    await NuvokLibrary.init();
    tmp = await Directory.systemTemp.createTemp('nuvok_sos_bateria');
    transport = _FakeTransport();
    mesh = MeshService.forTest(
      dirPath: tmp.path,
      transports: [transport],
      identity: MeshIdentity.create('Yo'),
    );
    LocationService.debugCurrent =
        () async => LocationResult(LocationStatus.permissionDenied);
    radioModes.clear();
    messenger.setMockMethodCallHandler(const MethodChannel('nuvok/ble_mesh'),
        (call) async {
      if (call.method == 'setPowerMode') {
        radioModes.add((call.arguments as Map)['mode'] as String);
      }
      return true;
    });
    saver.debugMesh = mesh;
    await mesh.start();
  });

  tearDown(() async {
    if (saver.enabled) await saver.toggle();
    saver.debugReset();
    MeshPowerController.instance.setSosActive(false);
    LocationService.debugCurrent = null;
    await mesh.stop();
    messenger.setMockMethodCallHandler(
        const MethodChannel('nuvok/ble_mesh'), null);
    if (tmp.existsSync()) tmp.deleteSync(recursive: true);
  });

  test('la batería crítica no apaga un SOS en curso', () async {
    await mesh.startSos(note: 'atrapada');
    final before = transport.sosSent;

    await saver.debugSetBattery(level: 8, state: 'discharging');

    expect(saver.autoEnabled, isTrue, reason: 'el ahorro sí debe actuar');
    expect(mesh.running.value, isTrue);
    expect(mesh.sosActive.value, isTrue);
    await mesh.debugBroadcastSosNow();
    expect(transport.sosSent, before + 1, reason: 'el SOS sigue saliendo');
  });

  test('sin SOS, la batería crítica tampoco deja sordo al teléfono', () async {
    await saver.debugSetBattery(level: 8, state: 'discharging');

    expect(saver.autoEnabled, isTrue);
    expect(mesh.running.value, isTrue,
        reason: 'hay que seguir oyendo el SOS de un vecino');
  });

  test('encender el ahorro a mano no apaga un SOS en curso', () async {
    await mesh.startSos();
    await saver.toggle();

    expect(saver.enabled, isTrue);
    expect(mesh.running.value, isTrue);
    expect(mesh.sosActive.value, isTrue);
  });

  test('sin SOS, el ahorro a mano sí pausa la malla y la devuelve', () async {
    await saver.toggle();
    expect(mesh.running.value, isFalse);

    await saver.toggle();
    expect(mesh.running.value, isTrue);
  });

  test('pedir SOS con la malla pausada la vuelve a encender', () async {
    await saver.toggle();
    expect(mesh.running.value, isFalse);

    await mesh.startSos(note: 'auxilio');

    expect(mesh.running.value, isTrue);
    expect(transport.sosSent, greaterThan(0),
        reason: 'decir «SOS activo» sin emitir nada es mentir');
  });

  test('la regla: solo se pausa a mano y sin un SOS propio', () {
    expect(saverMayStopMesh(auto: false, ownSos: false), isTrue);
    expect(saverMayStopMesh(auto: true, ownSos: false), isFalse);
    expect(saverMayStopMesh(auto: false, ownSos: true), isFalse);
    expect(saverMayStopMesh(auto: true, ownSos: true), isFalse);
  });

  test('el SOS propio mantiene la radio al máximo aunque caduque el ajeno',
      () async {
    final power = MeshPowerController.instance..start();
    await saver.debugSetBattery(level: 40, state: 'discharging');

    power.setSosActive(true);
    power.boostForIncomingSos();
    power.debugExpireIncomingSos();
    await Future<void>.delayed(Duration.zero);
    expect(radioModes.last, 'performance');

    power.setSosActive(false);
    await Future<void>.delayed(Duration.zero);
    expect(radioModes.last, 'balanced');
  });

  test('cancelar el SOS propio no baja la radio si un vecino pide ayuda',
      () async {
    final power = MeshPowerController.instance..start();
    await saver.debugSetBattery(level: 40, state: 'discharging');

    power.boostForIncomingSos();
    power.setSosActive(true);
    power.setSosActive(false);
    await Future<void>.delayed(Duration.zero);
    expect(radioModes.last, 'performance');

    power.debugExpireIncomingSos();
    await Future<void>.delayed(Duration.zero);
    expect(radioModes.last, 'balanced');
  });
}
