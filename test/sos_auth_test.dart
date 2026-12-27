import 'package:flutter_test/flutter_test.dart';
import 'package:nuvok/modules/mesh/sos_auth.dart';

/// El canal de emergencia va en claro para que cualquiera pueda OÍR un grito
/// de auxilio. Esa apertura no puede significar que cualquiera pueda CALLARLO.
void main() {
  test('quien lanzó el SOS puede cancelarlo', () {
    final secret = newSosSecret();
    final commitment = sosCommitmentFor(secret);
    expect(sosCancelIsAuthentic(commitment: commitment, secret: secret), isTrue);
  });

  test('quien solo OYÓ el SOS no puede cancelarlo', () {
    final secret = newSosSecret();
    final commitment = sosCommitmentFor(secret);
    // El atacante ve la huella pasar por el aire: es lo único que viaja.
    expect(sosCancelIsAuthentic(commitment: commitment, secret: commitment),
        isFalse,
        reason: 'reenviar la huella como si fuera el secreto no puede colar');
    expect(
        sosCancelIsAuthentic(commitment: commitment, secret: newSosSecret()),
        isFalse);
  });

  test('sin huella conocida se rechaza, no se acepta a ciegas', () {
    final secret = newSosSecret();
    expect(sosCancelIsAuthentic(commitment: null, secret: secret), isFalse,
        reason: 'ante la duda, seguir buscando a la persona');
    expect(sosCancelIsAuthentic(commitment: '', secret: secret), isFalse);
  });

  test('una cancelación sin secreto se rechaza', () {
    final commitment = sosCommitmentFor(newSosSecret());
    expect(sosCancelIsAuthentic(commitment: commitment, secret: null), isFalse);
    expect(sosCancelIsAuthentic(commitment: commitment, secret: ''), isFalse);
  });

  test('dos secretos nunca coinciden', () {
    final vistos = {for (var i = 0; i < 500; i++) newSosSecret()};
    expect(vistos, hasLength(500), reason: 'secreto predecible = sin defensa');
  });

  test('la huella no revela el secreto', () {
    final secret = newSosSecret();
    final commitment = sosCommitmentFor(secret);
    expect(commitment, isNot(contains(secret)));
    expect(commitment.length, 32);
  });

  group('SosCommitments', () {
    test('recuerda por remitente y solo acepta a su dueño', () {
      final store = SosCommitments();
      final ana = newSosSecret();
      final beto = newSosSecret();
      store.remember('ana', sosCommitmentFor(ana));
      store.remember('beto', sosCommitmentFor(beto));

      expect(store.accepts('ana', ana), isTrue);
      expect(store.accepts('ana', beto), isFalse,
          reason: 'el secreto de Beto no puede callar el SOS de Ana');
      expect(store.accepts('beto', beto), isTrue);
    });

    test('un remitente desconocido no puede cancelar nada', () {
      final store = SosCommitments();
      expect(store.accepts('nadie', newSosSecret()), isFalse);
    });

    test('el secreto de un SOS ya cerrado no vale para el siguiente', () {
      final store = SosCommitments();
      final primero = newSosSecret();
      store.remember('ana', sosCommitmentFor(primero));
      expect(store.close('ana', primero), isTrue);
      expect(store.isCalling('ana'), isFalse);

      final segundo = newSosSecret();
      store.remember('ana', sosCommitmentFor(segundo));
      store.close('ana', primero);
      expect(store.isCalling('ana'), isTrue);

      store.close('ana', segundo);
      expect(store.isCalling('ana'), isFalse);
    });

    test('cerrar un SOS no cierra otro que siga abierto con ese nombre', () {
      final store = SosCommitments();
      final ana = newSosSecret();
      final otro = newSosSecret();
      for (final orden in [
        [ana, otro],
        [otro, ana],
      ]) {
        final id = 'ana-${orden.indexOf(ana)}';
        for (final s in orden) {
          store.remember(id, sosCommitmentFor(s));
        }
        expect(store.close(id, otro), isTrue);
        expect(store.isCalling(id), isTrue,
            reason: 'da igual cuál llegó primero: Ana sigue pidiendo auxilio');
        expect(store.close(id, ana), isTrue);
        expect(store.isCalling(id), isFalse);
      }
    });

    test('repetir una cancelación no cambia nada', () {
      final store = SosCommitments();
      final s = newSosSecret();
      store.remember('ana', sosCommitmentFor(s));
      expect(store.close('ana', s), isTrue);
      expect(store.close('ana', s), isFalse);
      expect(store.isCalling('ana'), isFalse);
    });

    test('la cancelación que llega antes que su SOS también lo cierra', () {
      final store = SosCommitments();
      final s = newSosSecret();
      expect(store.close('ana', s), isFalse);
      expect(store.remember('ana', sosCommitmentFor(s)), isFalse);
      expect(store.isCalling('ana'), isFalse);
    });

    test('cancelaciones inventadas no cierran ni impiden abrir un SOS', () {
      final store = SosCommitments();
      final ana = newSosSecret();
      for (var i = 0; i < SosCommitments.maxPerSender * 3; i++) {
        store.close('ana', newSosSecret());
      }
      store.remember('ana', sosCommitmentFor(ana));
      for (var i = 0; i < SosCommitments.maxPerSender * 3; i++) {
        store.close('ana', newSosSecret());
      }
      expect(store.isCalling('ana'), isTrue);
      expect(store.close('ana', ana), isTrue);
    });

    test('al llenarse olvida primero el cancelado más antiguo', () {
      final store = SosCommitments();
      final viejos = [
        for (var i = 0; i <= SosCommitments.maxPerSender; i++) newSosSecret()
      ];
      for (final s in viejos) {
        store.remember('ana', sosCommitmentFor(s));
        store.close('ana', s);
      }
      expect(store.remember('ana', sosCommitmentFor(viejos.last)), isFalse);
      expect(store.remember('ana', sosCommitmentFor(viejos[1])), isFalse);
    });

    test('una copia atrasada de un SOS cerrado no lo reabre', () {
      final store = SosCommitments();
      final s = newSosSecret();
      store.remember('ana', sosCommitmentFor(s));
      store.close('ana', s);
      store.remember('ana', sosCommitmentFor(s));
      expect(store.isCalling('ana'), isFalse);
    });

    test('un SOS sin huella no lo puede cerrar nadie', () {
      final store = SosCommitments();
      final s = newSosSecret();
      store.remember('ana', null);
      store.remember('ana', sosCommitmentFor(s));
      store.close('ana', s);
      expect(store.isCalling('ana'), isTrue);
    });

    test('la memoria está acotada y al llenarse no se calla a nadie', () {
      final store = SosCommitments();
      final muchos = [
        for (var i = 0; i < SosCommitments.maxPerSender + 5; i++) newSosSecret()
      ];
      for (final s in muchos) {
        store.remember('ana', sosCommitmentFor(s));
      }
      final ana = newSosSecret();
      store.remember('ana', sosCommitmentFor(ana));
      for (final s in muchos) {
        store.close('ana', s);
      }
      expect(store.isCalling('ana'), isTrue);
    });

    test('una huella vacía no borra la que ya había', () {
      final store = SosCommitments();
      final s = newSosSecret();
      store.remember('ana', sosCommitmentFor(s));
      store.remember('ana', null);
      store.remember('ana', '');
      expect(store.accepts('ana', s), isTrue,
          reason: 'un sobre viejo sin huella no puede desarmar la defensa');
    });
  });
}
