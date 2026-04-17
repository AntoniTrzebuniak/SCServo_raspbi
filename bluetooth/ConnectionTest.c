#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <bluetooth/bluetooth.h>
#include <bluetooth/rfcomm.h>
#include <bluetooth/sdp.h>
#include <bluetooth/sdp_lib.h>

sdp_session_t *register_service() {
    uint32_t svc_uuid_int[] = { 0, 0, 0, 0x1101 };
    uuid_t svc_uuid;
    sdp_uuid128_create(&svc_uuid, &svc_uuid_int);

    sdp_record_t *record = sdp_record_alloc();
    sdp_set_service_id(record, svc_uuid);

    // Rejestracja protokołów (L2CAP + RFCOMM)
    uuid_t l2cap_uuid, rfcomm_uuid;
    sdp_uuid16_create(&l2cap_uuid, L2CAP_UUID);
    sdp_uuid16_create(&rfcomm_uuid, RFCOMM_UUID);

    sdp_list_t *l2cap_list = sdp_list_append(NULL, &l2cap_uuid);
    sdp_list_t *proto_l2cap = sdp_list_append(NULL, l2cap_list);

    sdp_data_t *channel = sdp_data_alloc(SDP_UINT8, &(uint8_t){1});
    sdp_list_t *rfcomm_list = sdp_list_append(NULL, &rfcomm_uuid);
    sdp_list_append(rfcomm_list, channel);
    sdp_list_t *proto_rfcomm = sdp_list_append(NULL, rfcomm_list);

    sdp_list_t *root_list = sdp_list_append(NULL, proto_l2cap);
    sdp_list_append(root_list, proto_rfcomm);

    sdp_set_access_protos(record, root_list);
    sdp_set_info_attr(record, "Serial Port", "RPi", "SPP");

    sdp_session_t *session = sdp_connect(BDADDR_ANY, BDADDR_LOCAL, SDP_RETRY_IF_BUSY);
    if (!session) return NULL;
    
    sdp_record_register(session, record, 0);

    // Czyszczenie list (nie rekordu)
    sdp_list_free(l2cap_list, NULL);
    sdp_list_free(rfcomm_list, NULL);
    sdp_list_free(root_list, NULL);

    return session;
}

int main() {
    struct sockaddr_rc loc_addr = { 0 }, rem_addr = { 0 };
    char buf[1024] = { 0 };
    int s, client, bytes_read;
    socklen_t opt = sizeof(rem_addr);

    // 1. Rejestracja w SDP (zamiast sdptool)
    sdp_session_t *session = register_service();
    if (!session) {
        printf("Blad rejestracji usługi SDP. Czy masz uprawnienia sudo?\n");
        return 1;
    }
    printf("Usluga SPP zarejestrowana.\n");

    // 2. Gniazdo RFCOMM
    s = socket(AF_BLUETOOTH, SOCK_STREAM, BTPROTO_RFCOMM);
    loc_addr.rc_family = AF_BLUETOOTH;
    loc_addr.rc_bdaddr = *BDADDR_ANY;
    loc_addr.rc_channel = (uint8_t) 1;
    bind(s, (struct sockaddr *)&loc_addr, sizeof(loc_addr));

    listen(s, 1);
    printf("Czekam na polaczenie na kanale 1...\n");

    client = accept(s, (struct sockaddr *)&rem_addr, &opt);
    ba2str(&rem_addr.rc_bdaddr, buf);
    printf("Polaczono z: %s\n", buf);

    while(1) {
        memset(buf, 0, sizeof(buf));
        bytes_read = read(client, buf, sizeof(buf) - 1);
        if (bytes_read > 0) {
            printf("Odebrano: %s\n", buf);
        } else {
            printf("Rozlaczono.\n");
            break;
        }
    }

    close(client);
    close(s);
    if(session) sdp_close(session);
    return 0;
}