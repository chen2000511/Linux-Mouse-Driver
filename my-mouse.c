#include <linux/module.h>
#include <linux/hid.h>
#include <linux/input.h>

#define DRIVER_NAME "G402-driver"
#define MY_MOUSE_VID 0x046d
#define MY_MOUSE_PID 0xc07e

struct my_mouse {
    struct hid_device *hid;
    struct input_dev *input;
};

static int my_mouse_raw_event(struct hid_device *hdev, struct hid_report *report, u8 *data, int size) {
    printk("Raw event data: %*ph\n", size, data);
    if (size > 8)
        return 0;

    struct my_mouse *mouse = hid_get_drvdata(hdev);
    int dx = (int8_t)data[2];
    int dy = (int8_t)data[4];
    int wheel = (int8_t)data[6];

    input_report_rel(mouse->input, REL_X, dx);
    input_report_rel(mouse->input, REL_Y, dy);
    input_report_rel(mouse->input, REL_WHEEL, wheel);

    int left_btn = data[0] & 0x01;
    int right_btn = data[0] & 0x02;
    int up_side_btn = data[0] & 0x10;
    int down_side_btn = data[0] & 0x08;

    input_report_key(mouse->input, BTN_LEFT, left_btn);
    input_report_key(mouse->input, BTN_RIGHT, right_btn);

    if (up_side_btn) {
        printk("up side");
        input_report_key(mouse->input, KEY_LEFTCTRL, 1);
        input_report_key(mouse->input, KEY_V, 1);
        input_sync(mouse->input);

        input_report_key(mouse->input, KEY_V, 0);
        input_report_key(mouse->input, KEY_LEFTCTRL, 0);
        input_sync(mouse->input);
    }

    if (down_side_btn) {
        printk("down side");
        input_report_key(mouse->input, KEY_LEFTCTRL, 1);
        input_report_key(mouse->input, KEY_C, 1);
        input_sync(mouse->input);

        input_report_key(mouse->input, KEY_C, 0);
        input_report_key(mouse->input, KEY_LEFTCTRL, 0);
        input_sync(mouse->input);
    }

    input_sync(mouse->input);
    return 0;
}

static int my_mouse_probe(struct hid_device *hdev, const struct hid_device_id *id)
{
    struct my_mouse *mouse;
    int ret;

    mouse = devm_kzalloc(&hdev->dev, sizeof(struct my_mouse), GFP_KERNEL);
    if (!mouse)
        return -ENOMEM;

    mouse->hid = hdev;
    hid_set_drvdata(hdev, mouse);

    ret = hid_parse(hdev);
    if (ret)
        return ret;

    mouse->input = devm_input_allocate_device(&hdev->dev);
    if (!mouse->input) {
        dev_err(&hdev->dev, "Unable to allocate input device\n");
        return -ENOMEM;
    }

    mouse->input->name = DRIVER_NAME;
    mouse->input->id.bustype = BUS_USB;
    mouse->input->id.vendor = MY_MOUSE_VID;
    mouse->input->id.product = MY_MOUSE_PID;
    mouse->input->id.version = 1;

    __set_bit(EV_KEY, mouse->input->evbit);
    __set_bit(EV_REL, mouse->input->evbit);
    __set_bit(BTN_LEFT, mouse->input->keybit);
    __set_bit(BTN_RIGHT, mouse->input->keybit);
    __set_bit(REL_X, mouse->input->relbit);
    __set_bit(REL_Y, mouse->input->relbit);
    __set_bit(REL_WHEEL, mouse->input->relbit);
    __set_bit(KEY_LEFTCTRL, mouse->input->keybit);
    __set_bit(KEY_V, mouse->input->keybit);
    __set_bit(KEY_C, mouse->input->keybit);

    ret = input_register_device(mouse->input);
    if (ret) {
        dev_err(&hdev->dev, "Unable to register input device\n");
        return ret;
    }

    ret = hid_hw_start(hdev, HID_CONNECT_HIDRAW);
    if (ret) {
        dev_err(&hdev->dev, "hid_hw_start failed\n");
        return ret;
    }

    ret = hid_hw_open(hdev);
    if (ret) {
        dev_err(&hdev->dev, "hid_hw_open failed\n");
        hid_hw_stop(hdev);
        return ret;
    }

    printk("mouse connected");
    return 0;
}

static void my_mouse_remove(struct hid_device *hdev)
{
    hid_hw_close(hdev);
    hid_hw_stop(hdev);
    printk("mouse disconnect");
}

static const struct hid_device_id my_mouse_id_table[] = {
    { HID_USB_DEVICE(MY_MOUSE_VID, MY_MOUSE_PID) },
    { }
};

MODULE_DEVICE_TABLE(hid, my_mouse_id_table);

static struct hid_driver my_mouse_driver = {
    .name = "my_mouse_driver",
    .id_table = my_mouse_id_table,
    .probe = my_mouse_probe,
    .remove = my_mouse_remove,
    .raw_event = my_mouse_raw_event,
};

module_hid_driver(my_mouse_driver);

MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("My Custom Mouse Driver");
MODULE_LICENSE("GPL");
